#include "shortcut_inhibit.hpp"

#include "raylib.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#if defined(PARADE_FORCE_WAYLAND)
extern "C" void glfwInitHint(int hint, int value);
extern "C" int glfwGetPlatform(void);
// GLFW_PLATFORM, GLFW_PLATFORM_WAYLAND, GLFW_WAYLAND_LIBDECOR and
// GLFW_WAYLAND_DISABLE_LIBDECOR from GLFW 3.4 glfw3.h.
constexpr int kGlfwPlatform = 0x00050003;
constexpr int kGlfwPlatformWayland = 0x00060003;
constexpr int kGlfwWaylandLibdecor = 0x00053001;
constexpr int kGlfwWaylandDisableLibdecor = 0x00038002;
#endif

#if defined(PARADE_HAS_WAYLAND)
#include <wayland-client.h>

#include "keyboard-shortcuts-inhibit-client-protocol.h"
#endif

namespace {
#if defined(PARADE_HAS_WAYLAND)
constexpr int kMaxSeats = 4;

struct Inhibit {
  wl_display* display = nullptr;
  wl_registry* registry = nullptr;
  wl_surface* surface = nullptr;
  wl_seat* seats[kMaxSeats] = {};
  int seatCount = 0;
  zwp_keyboard_shortcuts_inhibit_manager_v1* manager = nullptr;
  zwp_keyboard_shortcuts_inhibitor_v1* inhibitors[kMaxSeats] = {};
  int inhibitorCount = 0;
  bool sawGlobal = false;
  bool loggedMissing = false;
  bool synced = false;
};

Inhibit g;
void* skippedSurface = nullptr;
bool announced = false;

void onInhibitorActive(void*, zwp_keyboard_shortcuts_inhibitor_v1*) {
  if (!announced) {
    std::fprintf(stderr, "Parade: Super and other desktop shortcuts stay inside the game\n");
    announced = true;
  }
}

void onInhibitorInactive(void*, zwp_keyboard_shortcuts_inhibitor_v1*) {
  std::fprintf(stderr, "Parade: the desktop turned its shortcuts back on\n");
}

const zwp_keyboard_shortcuts_inhibitor_v1_listener kInhibitorListener{onInhibitorActive, onInhibitorInactive};

void tryInhibit(Inhibit* st) {
  if (!st->display || !st->surface || !st->manager || st->seatCount == 0 || st->inhibitorCount > 0) return;
  for (int i = 0; i < st->seatCount; ++i) {
    auto* inhibitor =
        zwp_keyboard_shortcuts_inhibit_manager_v1_inhibit_shortcuts(st->manager, st->surface, st->seats[i]);
    if (!inhibitor) continue;
    zwp_keyboard_shortcuts_inhibitor_v1_add_listener(inhibitor, &kInhibitorListener, nullptr);
    st->inhibitors[st->inhibitorCount++] = inhibitor;
  }
  wl_display_flush(st->display);
}

void onSeatCaps(void*, wl_seat*, uint32_t) {}
void onSeatName(void*, wl_seat*, const char*) {}

const wl_seat_listener kSeatListener{onSeatCaps, onSeatName};

void onGlobal(void* data, wl_registry* registry, uint32_t name, const char* interface, uint32_t version) {
  auto* st = static_cast<Inhibit*>(data);
  st->sawGlobal = true;
  if (std::strcmp(interface, wl_seat_interface.name) == 0 && st->seatCount < kMaxSeats) {
    uint32_t ver = version < 1 ? version : 1;
    auto* seat = static_cast<wl_seat*>(wl_registry_bind(registry, name, &wl_seat_interface, ver));
    if (seat) {
      wl_seat_add_listener(seat, &kSeatListener, nullptr);
      st->seats[st->seatCount++] = seat;
    }
  } else if (std::strcmp(interface, zwp_keyboard_shortcuts_inhibit_manager_v1_interface.name) == 0 &&
             !st->manager) {
    uint32_t ver = version < 1 ? version : 1;
    st->manager = static_cast<zwp_keyboard_shortcuts_inhibit_manager_v1*>(wl_registry_bind(
        registry, name, &zwp_keyboard_shortcuts_inhibit_manager_v1_interface, ver));
  }
  tryInhibit(st);
}

void onGlobalRemove(void*, wl_registry*, uint32_t) {}

const wl_registry_listener kRegistryListener{onGlobal, onGlobalRemove};

// GetWindowHandle() is a wl_surface* only while GLFW is actually on Wayland.
// On X11 it is a pointer to a window id, which must not be treated as a proxy.
bool isWaylandSurface(void* handle) {
  if (!handle) return false;
#if defined(PARADE_FORCE_WAYLAND)
  return glfwGetPlatform() == kGlfwPlatformWayland;
#else
  const wl_interface* iface = nullptr;
  std::memcpy(&iface, handle, sizeof(iface));
  return iface == &wl_surface_interface;
#endif
}

void destroyInhibit() {
  for (int i = 0; i < g.inhibitorCount; ++i) {
    if (g.inhibitors[i]) zwp_keyboard_shortcuts_inhibitor_v1_destroy(g.inhibitors[i]);
  }
  if (g.manager) zwp_keyboard_shortcuts_inhibit_manager_v1_destroy(g.manager);
  for (int i = 0; i < g.seatCount; ++i) {
    if (g.seats[i]) wl_seat_destroy(g.seats[i]);
  }
  if (g.registry) wl_registry_destroy(g.registry);
  g = {};
}

// Ask for the shortcut inhibitor, then let GLFW dispatch the reply. A private
// Wayland queue plus roundtrip here steals events from GLFW and the window
// never maps: the process runs, but nothing appears.
bool install(void* handle) {
  if (!isWaylandSurface(handle)) {
    std::fprintf(stderr, "Parade: not a Wayland window, so the Super key can still leave the game\n");
    return false;
  }
  auto* surface = static_cast<wl_surface*>(handle);
  g.surface = surface;
  g.display = wl_proxy_get_display(reinterpret_cast<wl_proxy*>(surface));
  g.registry = wl_display_get_registry(g.display);
  if (!g.display || !g.registry) {
    destroyInhibit();
    return false;
  }
  wl_registry_add_listener(g.registry, &kRegistryListener, &g);
  wl_display_flush(g.display);
  return true;
}
#endif
}  // namespace

void preferNativeWayland() {
#if defined(PARADE_FORCE_WAYLAND)
  const char* display = std::getenv("WAYLAND_DISPLAY");
  if (display && display[0] != '\0') {
    glfwInitHint(kGlfwPlatform, kGlfwPlatformWayland);
    // libdecor's client-side frame never commits the window buffer on Hyprland,
    // so the process runs and the window stays invisible. Server-side decorations
    // are enough here.
    glfwInitHint(kGlfwWaylandLibdecor, kGlfwWaylandDisableLibdecor);
  }
#else
  (void)0;
#endif
}

void maintainShortcutInhibit() {
#if defined(PARADE_HAS_WAYLAND)
  void* handle = GetWindowHandle();
  if (!handle || handle == skippedSurface) return;
  if (g.surface == handle) {
    // GLFW does not read this registry on its own. One roundtrip on the
    // default queue, after the window has already mapped, delivers it.
    if (!g.synced && g.display) {
      g.synced = true;
      wl_display_roundtrip(g.display);
    }
    if (g.sawGlobal && g.inhibitorCount == 0 && !g.loggedMissing) {
      std::fprintf(stderr, "Parade: this desktop will not let the game hold onto the Super key\n");
      g.loggedMissing = true;
    }
    return;
  }
  destroyInhibit();
  if (!install(handle)) skippedSurface = handle;
#else
  (void)0;
#endif
}

void shutdownShortcutInhibit() {
#if defined(PARADE_HAS_WAYLAND)
  destroyInhibit();
  skippedSurface = nullptr;
#endif
}
