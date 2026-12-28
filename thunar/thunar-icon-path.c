/* vi:set et ai sw=2 sts=2 ts=2: */
/*-
 * Copyright (c) 2026 Rafael Ruscher <rruscher@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program; if not, write to the Free Software Foundation, Inc., 59 Temple
 * Place, Suite 330, Boston, MA  02111-1307  USA
 */


#include "thunar/thunar-column-strip.h"
#include "thunar/thunar-columns-view.h"
#include "thunar/thunar-gio-extensions.h"
#include "thunar/thunar-gtk-extensions.h"
#include "thunar/thunar-icon-path.h"
#include "thunar/thunar-location-button.h"
#include "thunar/thunar-navigator.h"
#include "thunar/thunar-preferences.h"
#include "thunar/thunar-util.h"
#include "thunar/thunar-window.h"

#include <libxfce4util/libxfce4util.h>



#define ICON_SIZE (48)



static void
thunar_icon_path_dispose (GObject *object);
static void
thunar_icon_path_follow_columns (ThunarIconPath *icon_path);



struct _ThunarIconPath
{
  GtkScrolledWindow __parent__;

  ThunarColumnStrip   *strip;
  ThunarActionManager *action_mgr;

  /* the view below; the widget tree owns it */
  ThunarStandardView *view;

  /* the adjustment of the columns, while the view has them */
  GtkAdjustment *columns_adjustment;

  /* one ThunarLocationButton for each cell; the strip owns them */
  GPtrArray *tiles;

  /* activating a tile emits "clicked" as well */
  gboolean updating;
};



G_DEFINE_FINAL_TYPE (ThunarIconPath, thunar_icon_path, GTK_TYPE_SCROLLED_WINDOW)



static void
thunar_icon_path_class_init (ThunarIconPathClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = thunar_icon_path_dispose;

  gtk_widget_class_set_css_name (GTK_WIDGET_CLASS (klass), "iconpath");
}



static void
thunar_icon_path_change_directory (ThunarIconPath *icon_path,
                                   ThunarFile     *directory)
{
  if (icon_path->view != NULL)
    thunar_standard_view_show_contents (icon_path->view, directory);
}



static void
thunar_icon_path_open_new_tab (ThunarIconPath *icon_path,
                               ThunarFile     *directory)
{
  if (icon_path->view != NULL)
    thunar_navigator_open_new_tab (THUNAR_NAVIGATOR (icon_path->view), directory);
}



static void
thunar_icon_path_init (ThunarIconPath *icon_path)
{
  ThunarPreferences *preferences = thunar_preferences_get ();

  icon_path->tiles = g_ptr_array_new ();

  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (icon_path), GTK_POLICY_ALWAYS, GTK_POLICY_NEVER);
  gtk_scrolled_window_set_overlay_scrolling (GTK_SCROLLED_WINDOW (icon_path), FALSE);
  gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (icon_path), GTK_SHADOW_IN);

  icon_path->action_mgr = g_object_new (THUNAR_TYPE_ACTION_MANAGER, "widget", GTK_WIDGET (icon_path), NULL);
  g_signal_connect_swapped (icon_path->action_mgr, "change-directory", G_CALLBACK (thunar_icon_path_change_directory), icon_path);
  g_signal_connect_swapped (icon_path->action_mgr, "open-new-tab", G_CALLBACK (thunar_icon_path_open_new_tab), icon_path);

  icon_path->strip = THUNAR_COLUMN_STRIP (thunar_column_strip_new ());
  g_object_bind_property (preferences, "last-columns-view-column-width", icon_path->strip, "desired-width", G_BINDING_SYNC_CREATE);
  gtk_container_add (GTK_CONTAINER (icon_path), GTK_WIDGET (icon_path->strip));
  gtk_widget_show (GTK_WIDGET (icon_path->strip));

  /* the columns can be known to scroll further than the path until both have
   * their new size */
  g_signal_connect_object (gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (icon_path->strip)), "changed",
                           G_CALLBACK (thunar_icon_path_follow_columns), icon_path, G_CONNECT_SWAPPED);

  atk_object_set_name (gtk_widget_get_accessible (GTK_WIDGET (icon_path)), _("Path"));
  g_object_unref (preferences);
}



static void
thunar_icon_path_dispose (GObject *object)
{
  ThunarIconPath *icon_path = THUNAR_ICON_PATH (object);

  thunar_icon_path_set_view (icon_path, NULL);
  g_clear_object (&icon_path->action_mgr);
  g_clear_pointer (&icon_path->tiles, g_ptr_array_unref);

  (*G_OBJECT_CLASS (thunar_icon_path_parent_class)->dispose) (object);
}



static void
thunar_icon_path_columns_resized (ThunarIconPath *icon_path)
{
  /* the last column can end after the last icon */
  thunar_column_strip_set_minimum_width (icon_path->strip, gtk_adjustment_get_upper (icon_path->columns_adjustment));
}



static void
thunar_icon_path_follow_columns (ThunarIconPath *icon_path)
{
  if (icon_path->columns_adjustment != NULL)
    gtk_adjustment_set_value (gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (icon_path->strip)),
                              gtk_adjustment_get_value (icon_path->columns_adjustment));
}



/* Only the last tile, the selection, is active */
static void
thunar_icon_path_update_active (ThunarIconPath *icon_path)
{
  icon_path->updating = TRUE;
  for (guint n = 0; n < icon_path->tiles->len; ++n)
    gtk_toggle_button_set_active (g_ptr_array_index (icon_path->tiles, n), n + 1 == icon_path->tiles->len);
  icon_path->updating = FALSE;
}



static void
thunar_icon_path_tile_clicked (ThunarIconPath       *icon_path,
                               gboolean              open_in_tab,
                               ThunarLocationButton *tile)
{
  ThunarFile *file = thunar_location_button_get_file (tile);

  if (icon_path->updating || icon_path->view == NULL)
    return;

  thunar_icon_path_update_active (icon_path);

  if (file == NULL || !thunar_file_is_directory (file))
    return;

  if (open_in_tab)
    thunar_icon_path_open_new_tab (icon_path, file);
  else
    thunar_icon_path_change_directory (icon_path, file);
}



/* Opens the selected files, which only the last tile can stand for */
static gboolean
thunar_icon_path_tile_button_press_event (ThunarIconPath       *icon_path,
                                          GdkEventButton       *event,
                                          ThunarLocationButton *tile)
{
  GtkWidget  *window = gtk_widget_get_toplevel (GTK_WIDGET (icon_path));
  ThunarFile *file = thunar_location_button_get_file (tile);

  if (event->type != GDK_2BUTTON_PRESS || event->button != 1 || (file != NULL && thunar_file_is_directory (file)))
    return FALSE;

  thunar_action_manager_activate_selected_files (thunar_window_get_action_manager (THUNAR_WINDOW (window)),
                                                 THUNAR_ACTION_MANAGER_CHANGE_DIRECTORY, NULL, TRUE);
  return TRUE;
}



/* The files to delete are those of the last tile, never an ancestor's */
static gboolean
thunar_icon_path_tile_key_press_event (ThunarIconPath *icon_path,
                                       GdkEventKey    *event,
                                       GtkWidget      *tile)
{
  if ((event->keyval != GDK_KEY_Delete && event->keyval != GDK_KEY_KP_Delete)
      || tile == g_ptr_array_index (icon_path->tiles, icon_path->tiles->len - 1))
    return FALSE;

  gtk_widget_error_bell (tile);
  return TRUE;
}



static gboolean
thunar_icon_path_tile_popup_menu (ThunarIconPath       *icon_path,
                                  ThunarLocationButton *tile)
{
  ThunarFile *file = thunar_location_button_get_file (tile);

  if (icon_path->view == NULL)
    return FALSE;

  if (file != NULL && thunar_file_is_directory (file))
    thunar_gtk_menu_run (thunar_location_button_create_menu (tile, icon_path->action_mgr,
                                                             thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (icon_path->view))));
  else
    thunar_standard_view_context_menu (icon_path->view);

  return TRUE;
}



/* The tile of several selected files drags all of them */
static void
thunar_icon_path_tile_drag_data_get (ThunarIconPath       *icon_path,
                                     GdkDragContext       *context,
                                     GtkSelectionData     *selection_data,
                                     guint                 info,
                                     guint                 timestamp,
                                     ThunarLocationButton *tile)
{
  g_auto (GStrv) uris = NULL;
  GList         *files;

  if (icon_path->view == NULL || thunar_location_button_get_file (tile) != NULL)
    return;

  files = thunar_file_list_to_thunar_g_file_list (thunar_view_get_selected_files (THUNAR_VIEW (icon_path->view)));
  uris = thunar_g_file_list_to_stringv (files);
  gtk_selection_data_set_uris (selection_data, uris);
  thunar_g_list_free_full (files);
}



static void
thunar_icon_path_append_tile (ThunarIconPath *icon_path)
{
  GtkWidget *tile = thunar_location_button_new ();
  GtkWidget *cell = gtk_overlay_new ();
  GtkWidget *arrow = gtk_image_new_from_icon_name ("fileviewer-folder-symbolic", GTK_ICON_SIZE_MENU);

  thunar_location_button_set_icon_size (THUNAR_LOCATION_BUTTON (tile), ICON_SIZE);
  gtk_widget_set_halign (tile, GTK_ALIGN_CENTER);
  g_signal_connect_swapped (tile, "location-button-clicked", G_CALLBACK (thunar_icon_path_tile_clicked), icon_path);
  g_signal_connect_swapped (tile, "button-press-event", G_CALLBACK (thunar_icon_path_tile_button_press_event), icon_path);
  g_signal_connect_swapped (tile, "key-press-event", G_CALLBACK (thunar_icon_path_tile_key_press_event), icon_path);
  g_signal_connect_swapped (tile, "popup-menu", G_CALLBACK (thunar_icon_path_tile_popup_menu), icon_path);
  g_signal_connect_swapped (tile, "drag-data-get", G_CALLBACK (thunar_icon_path_tile_drag_data_get), icon_path);
  gtk_container_add (GTK_CONTAINER (cell), tile);

  gtk_widget_set_no_show_all (arrow, TRUE);
  gtk_widget_set_halign (arrow, GTK_ALIGN_END);
  gtk_widget_set_valign (arrow, GTK_ALIGN_CENTER);
  gtk_overlay_add_overlay (GTK_OVERLAY (cell), arrow);
  gtk_overlay_set_overlay_pass_through (GTK_OVERLAY (cell), arrow, TRUE);
  g_object_bind_property (tile, "active", arrow, "visible", G_BINDING_SYNC_CREATE | G_BINDING_INVERT_BOOLEAN);

  gtk_widget_show (tile);
  gtk_widget_show (cell);
  g_ptr_array_add (icon_path->tiles, tile);
  thunar_column_strip_append (icon_path->strip, cell);
}



static void
thunar_icon_path_update (ThunarIconPath *icon_path)
{
  g_autoptr (GPtrArray) chain = NULL;
  ThunarFile           *current_directory = thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (icon_path->view));
  GList                *selection = thunar_view_get_selected_files (THUNAR_VIEW (icon_path->view));
  guint                 n_tiles;

  if (current_directory == NULL)
    return;

  chain = thunar_util_get_folder_chain (current_directory, thunar_standard_view_get_root (icon_path->view));

  /* in the columns the current directory is selected in its parent */
  if (selection != NULL && selection->data == current_directory)
    selection = NULL;

  n_tiles = chain->len + (selection != NULL);
  while (icon_path->tiles->len > n_tiles)
    {
      GtkWidget *tile = g_ptr_array_steal_index (icon_path->tiles, icon_path->tiles->len - 1);
      gtk_widget_destroy (gtk_widget_get_parent (tile));
    }
  while (icon_path->tiles->len < n_tiles)
    thunar_icon_path_append_tile (icon_path);

  for (guint n = 0; n < chain->len; ++n)
    thunar_location_button_set_file (g_ptr_array_index (icon_path->tiles, n), g_ptr_array_index (chain, n));

  if (selection != NULL && selection->next == NULL)
    {
      thunar_location_button_set_file (g_ptr_array_index (icon_path->tiles, chain->len), selection->data);
    }
  else if (selection != NULL)
    {
      guint            n_files = g_list_length (selection);
      g_autofree gchar *text = g_strdup_printf (ngettext ("%u item", "%u items", n_files), n_files);

      thunar_location_button_set_placeholder (g_ptr_array_index (icon_path->tiles, chain->len), "fileviewer-multiple", text);
    }

  thunar_icon_path_update_active (icon_path);

  if (thunar_window_is_opening_for_drag (gtk_widget_get_toplevel (GTK_WIDGET (icon_path))))
    thunar_column_strip_hold (icon_path->strip);
  else /* with columns below, the path moves together with them */
    thunar_column_strip_show_child (icon_path->strip, icon_path->columns_adjustment == NULL ? (gint) n_tiles - 1 : -1);
}



GtkWidget *
thunar_icon_path_new (void)
{
  return g_object_new (THUNAR_TYPE_ICON_PATH, NULL);
}



ThunarStandardView *
thunar_icon_path_get_view (ThunarIconPath *icon_path)
{
  return icon_path->view;
}



void
thunar_icon_path_set_view (ThunarIconPath     *icon_path,
                           ThunarStandardView *view)
{
  GtkRange *scroller = GTK_RANGE (gtk_scrolled_window_get_hscrollbar (GTK_SCROLLED_WINDOW (icon_path)));

  if (icon_path->view == view)
    return;

  g_signal_handlers_disconnect_by_func (gtk_range_get_adjustment (scroller), thunar_gtk_range_update_sensitive, scroller);
  if (icon_path->columns_adjustment != NULL)
    {
      g_signal_handlers_disconnect_by_data (icon_path->columns_adjustment, icon_path);
      g_clear_object (&icon_path->columns_adjustment);
    }
  if (icon_path->view != NULL)
    g_signal_handlers_disconnect_by_data (icon_path->view, icon_path);

  g_set_weak_pointer (&icon_path->view, view);
  if (view == NULL)
    return;

  g_signal_connect_object (view, "notify::selected-files", G_CALLBACK (thunar_icon_path_update), icon_path, G_CONNECT_SWAPPED);
  g_signal_connect_object (view, "notify::current-directory", G_CALLBACK (thunar_icon_path_update), icon_path, G_CONNECT_SWAPPED);
  g_signal_connect_object (view, "notify::root", G_CALLBACK (thunar_icon_path_update), icon_path, G_CONNECT_SWAPPED);

  if (THUNAR_IS_COLUMNS_VIEW (view))
    {
      /* the scroller moves the columns, which the path follows */
      icon_path->columns_adjustment = g_object_ref (gtk_scrolled_window_get_hadjustment (GTK_SCROLLED_WINDOW (view)));
      gtk_range_set_adjustment (scroller, icon_path->columns_adjustment);
      thunar_column_strip_show_child (icon_path->strip, -1);
      g_signal_connect_swapped (icon_path->columns_adjustment, "changed", G_CALLBACK (thunar_icon_path_columns_resized), icon_path);
      g_signal_connect_swapped (icon_path->columns_adjustment, "value-changed", G_CALLBACK (thunar_icon_path_follow_columns), icon_path);
      thunar_icon_path_columns_resized (icon_path);
    }
  else
    {
      gtk_range_set_adjustment (scroller, gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (icon_path->strip)));
      thunar_column_strip_set_minimum_width (icon_path->strip, 0);
    }

  g_signal_connect_object (gtk_range_get_adjustment (scroller), "changed", G_CALLBACK (thunar_gtk_range_update_sensitive), scroller, G_CONNECT_SWAPPED);
  thunar_gtk_range_update_sensitive (scroller);

  thunar_icon_path_update (icon_path);
}
