#include <gtk/gtk.h>
#include <cmath>
#include <numbers>

#ifdef FREEIDE_SHARED_GTK_FIX
#include <dlfcn.h>
// A shared HuxerUI resolves GTK calls at runtime, outside the linker's --wrap pass.
extern "C" __attribute__((visibility("default")))
void gtk_snapshot_transform_matrix(GtkSnapshot* snapshot, const graphene_matrix_t* matrix) {
  static const auto original = reinterpret_cast<decltype(&gtk_snapshot_transform_matrix)>(
      dlsym(RTLD_NEXT, "gtk_snapshot_transform_matrix"));
#else
extern "C" void __real_gtk_snapshot_transform_matrix(GtkSnapshot*, const graphene_matrix_t*);
extern "C" void __wrap_gtk_snapshot_transform_matrix(GtkSnapshot* snapshot, const graphene_matrix_t* matrix) {
  const auto original = __real_gtk_snapshot_transform_matrix;
#endif

// GTK 4.14's Cairo renderer cannot draw general matrix nodes. Express
// HuxerUI's uniform icon transforms as native 2D operations.
  double xx, yx, xy, yy, x, y;
  if (graphene_matrix_to_2d(matrix, &xx, &yx, &xy, &yy, &x, &y) && xx == yy && xy == -yx) {
    const graphene_point_t offset{static_cast<float>(x), static_cast<float>(y)};
    gtk_snapshot_translate(snapshot, &offset);
    // Uniform scale commutes with rotation. Splitting the angle across the scale
    // keeps GTK from folding it into the Cairo node and clipping the icon.
    gtk_snapshot_rotate(snapshot, static_cast<float>(std::atan2(yx, xx) * 180 / std::numbers::pi + 45));
    const float scale = static_cast<float>(std::hypot(xx, yx));
    gtk_snapshot_scale(snapshot, scale, scale);
    gtk_snapshot_rotate(snapshot, -45);
    return;
  }
  original(snapshot, matrix);
}
