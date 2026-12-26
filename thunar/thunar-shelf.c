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


#include "thunar/thunar-shelf.h"

#include "thunar/thunar-action-manager.h"
#include "thunar/thunar-browser.h"
#include "thunar/thunar-dialogs.h"
#include "thunar/thunar-dnd.h"
#include "thunar/thunar-gio-extensions.h"
#include "thunar/thunar-gtk-extensions.h"
#include "thunar/thunar-icon-factory.h"
#include "thunar/thunar-location-button.h"
#include "thunar/thunar-navigator.h"
#include "thunar/thunar-preferences.h"
#include "thunar/thunar-shelf-model.h"
#include "thunar/thunar-standard-view.h"
#include "thunar/thunar-util.h"
#include "thunar/thunar-view.h"
#include "thunar/thunar-window.h"

#include <gdk/gdkkeysyms.h>
#include <libxfce4util/libxfce4util.h>



#define ICON_SIZE (48)
#define MINIMUM_CELL_WIDTH (90)
#define MINIMUM_CELL_HEIGHT (80)
#define MAXIMUM_ROWS (4)



static void
thunar_shelf_dispose (GObject *object);
static void
thunar_shelf_cells_size_allocate (GtkWidget     *widget,
                                  GtkAllocation *allocation);
static gboolean
thunar_shelf_cells_draw (GtkWidget *widget,
                         cairo_t   *cr);
static void
thunar_shelf_open_file (ThunarWindow *window,
                        ThunarFile   *file,
                        gboolean      open_in_tab);
static void
thunar_shelf_style_updated (GtkWidget *widget);



/* The area with the cells, which places the icons by their item */
#define THUNAR_TYPE_SHELF_CELLS (thunar_shelf_cells_get_type ())
G_DECLARE_FINAL_TYPE (ThunarShelfCells, thunar_shelf_cells, THUNAR, SHELF_CELLS, GtkLayout)

struct _ThunarShelfCells
{
  GtkLayout __parent__;

  gint n_columns;
  gint cell_width;
  gint cell_height;

  /* cell which would get what is dragged, or -1, and the icon to show there */
  gint             drop_cell;
  cairo_surface_t *drop_icon;
};

struct _ThunarShelf
{
  GtkBox __parent__;

  ThunarShelfModel    *model;
  ThunarActionManager *action_mgr;

  GtkWidget        *scrolled_window;
  ThunarShelfCells *cells;
  GtkWidget        *status_label;

  /* locations being dragged over the cells */
  GList   *drop_locations;
  gboolean drop_occurred;

  /* a missing favorite which was clicked, while it is looked for again */
  ThunarShelfItem *sought_item;
  gboolean         sought_in_tab;

  gint n_rows;

  /* the divider being dragged: pointer and rows at its start */
  gdouble resize_start;
  gint    resize_rows;
};

static const GtkTargetEntry drop_targets[] = {
  { "text/uri-list", 0, 0 },
};



G_DEFINE_FINAL_TYPE (ThunarShelfCells, thunar_shelf_cells, GTK_TYPE_LAYOUT)
G_DEFINE_FINAL_TYPE (ThunarShelf, thunar_shelf, GTK_TYPE_BOX)



static void
thunar_shelf_cells_finalize (GObject *object)
{
  g_clear_pointer (&THUNAR_SHELF_CELLS (object)->drop_icon, cairo_surface_destroy);
  (*G_OBJECT_CLASS (thunar_shelf_cells_parent_class)->finalize) (object);
}



static void
thunar_shelf_cells_class_init (ThunarShelfCellsClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = thunar_shelf_cells_finalize;
  GTK_WIDGET_CLASS (klass)->size_allocate = thunar_shelf_cells_size_allocate;
  GTK_WIDGET_CLASS (klass)->draw = thunar_shelf_cells_draw;
}



static void
thunar_shelf_cells_init (ThunarShelfCells *cells)
{
  cells->n_columns = 1;
  cells->cell_width = MINIMUM_CELL_WIDTH;
  cells->cell_height = MINIMUM_CELL_HEIGHT;
  cells->drop_cell = -1;
}



/* The favorite of an icon; %NULL for a widget which is not on a shelf */
static ThunarShelfItem *
thunar_shelf_get_item (GtkWidget *tile)
{
  return tile != NULL ? g_object_get_data (G_OBJECT (tile), "shelf-item") : NULL;
}



static void
thunar_shelf_cells_get_cell_area (ThunarShelfCells *cells,
                                  guint             cell,
                                  GdkRectangle     *area)
{
  area->x = (cell % cells->n_columns) * cells->cell_width;
  area->y = (cell / cells->n_columns) * cells->cell_height;
  area->width = cells->cell_width;
  area->height = cells->cell_height;

  if (gtk_widget_get_direction (GTK_WIDGET (cells)) == GTK_TEXT_DIR_RTL)
    area->x = gtk_widget_get_allocated_width (GTK_WIDGET (cells)) - area->x - cells->cell_width;
}



static void
thunar_shelf_cells_size_allocate (GtkWidget     *widget,
                                  GtkAllocation *allocation)
{
  ThunarShelfCells  *cells = THUNAR_SHELF_CELLS (widget);
  g_autoptr (GList)  children = gtk_container_get_children (GTK_CONTAINER (widget));
  GdkRectangle       area;
  gint               n_rows = 1;
  gint               width;

  gtk_widget_set_allocation (widget, allocation);
  if (gtk_widget_get_realized (widget))
    gdk_window_move_resize (gtk_widget_get_window (widget), allocation->x, allocation->y, allocation->width, allocation->height);

  cells->n_columns = MAX (allocation->width / cells->cell_width, 1);
  for (GList *lp = children; lp != NULL; lp = lp->next)
    n_rows = MAX (n_rows, (gint) thunar_shelf_get_item (lp->data)->cell / cells->n_columns + 1);

  gtk_layout_set_size (GTK_LAYOUT (widget), allocation->width, n_rows * cells->cell_height);
  for (GList *lp = children; lp != NULL; lp = lp->next)
    {
      /* GTK wants every widget measured before it is placed */
      gtk_widget_get_preferred_width (lp->data, &width, NULL);
      thunar_shelf_cells_get_cell_area (cells, thunar_shelf_get_item (lp->data)->cell, &area);
      gtk_widget_size_allocate (lp->data, &area);
    }
}



/* Shows where a dragged file would become a favorite: a faint icon in the
 * free cell, unlike the open folder which receives files */
static gboolean
thunar_shelf_cells_draw (GtkWidget *widget,
                         cairo_t   *cr)
{
  ThunarShelfCells *cells = THUNAR_SHELF_CELLS (widget);
  GtkStyleContext  *context = gtk_widget_get_style_context (widget);
  GdkRectangle      area;

  gtk_render_background (context, cr, 0, 0, gtk_widget_get_allocated_width (widget), gtk_widget_get_allocated_height (widget));

  if (cells->drop_cell >= 0)
    {
      thunar_shelf_cells_get_cell_area (cells, cells->drop_cell, &area);
      area.y -= gtk_adjustment_get_value (gtk_scrollable_get_vadjustment (GTK_SCROLLABLE (widget)));

      gtk_style_context_save (context);
      gtk_style_context_add_class (context, "drop-cell");
      gtk_render_background (context, cr, area.x + 2, area.y + 2, area.width - 4, area.height - 4);
      gtk_render_frame (context, cr, area.x + 2, area.y + 2, area.width - 4, area.height - 4);
      gtk_style_context_restore (context);

      if (cells->drop_icon != NULL)
        {
          cairo_set_source_surface (cr, cells->drop_icon, area.x + (area.width - ICON_SIZE) / 2, area.y + 4);
          cairo_paint_with_alpha (cr, 0.4);
        }
    }

  return (*GTK_WIDGET_CLASS (thunar_shelf_cells_parent_class)->draw) (widget, cr);
}



/* The cell at a position of the visible area, or -1 outside of the columns */
static gint
thunar_shelf_cells_get_cell_at (ThunarShelfCells *cells,
                                gint              x,
                                gint              y)
{
  gint column;

  if (gtk_widget_get_direction (GTK_WIDGET (cells)) == GTK_TEXT_DIR_RTL)
    x = gtk_widget_get_allocated_width (GTK_WIDGET (cells)) - x;
  y += gtk_adjustment_get_value (gtk_scrollable_get_vadjustment (GTK_SCROLLABLE (cells)));

  column = x / cells->cell_width;
  return column < cells->n_columns ? y / cells->cell_height * cells->n_columns + column : -1;
}



static void
thunar_shelf_cells_set_drop_cell (ThunarShelfCells *cells,
                                  gint              cell)
{
  if (cells->drop_cell != cell)
    {
      cells->drop_cell = cell;
      gtk_widget_queue_draw (GTK_WIDGET (cells));
    }
}



static void
thunar_shelf_class_init (ThunarShelfClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = thunar_shelf_dispose;

  GTK_WIDGET_CLASS (klass)->style_updated = thunar_shelf_style_updated;

  gtk_widget_class_set_css_name (GTK_WIDGET_CLASS (klass), "shelf");
}



/* The view of the window with the shelf */
static GtkWidget *
thunar_shelf_get_view (ThunarShelf *shelf)
{
  return thunar_window_get_view (THUNAR_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (shelf))));
}



static void
thunar_shelf_change_directory (ThunarShelf *shelf,
                               ThunarFile  *directory)
{
  thunar_standard_view_show_contents (THUNAR_STANDARD_VIEW (thunar_shelf_get_view (shelf)), directory);
}



static void
thunar_shelf_open_new_tab (ThunarShelf *shelf,
                           ThunarFile  *directory)
{
  thunar_navigator_open_new_tab (THUNAR_NAVIGATOR (thunar_shelf_get_view (shelf)), directory);
}



static void
thunar_shelf_missing_response (GtkWidget        *dialog,
                               gint              response,
                               ThunarShelfModel *model)
{
  /* the shelf may have changed while the dialog was open */
  ThunarShelfItem *item = thunar_shelf_model_find (model, g_object_get_data (G_OBJECT (dialog), "location"));

  if (response == GTK_RESPONSE_REJECT && item != NULL)
    thunar_shelf_model_remove (model, item);
  gtk_widget_destroy (dialog);
}



/* Asks what to do with a favorite which cannot be reached; it only leaves
 * the shelf when the person says so */
static void
thunar_shelf_show_missing (ThunarShelf     *shelf,
                           ThunarShelfItem *item)
{
  g_autofree gchar *location = g_file_get_parse_name (item->location);
  g_autofree gchar *name = thunar_g_file_get_display_name (item->location);
  GtkWidget        *dialog;

  dialog = gtk_message_dialog_new (GTK_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (shelf))),
                                   GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE,
                                   _("\"%s\" is not available"), name);
  gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dialog),
                                            _("Nothing was found at %s. It may be on a volume which is not mounted, or it was moved or deleted."),
                                            location);
  gtk_dialog_add_button (GTK_DIALOG (dialog), _("_Remove from Shelf"), GTK_RESPONSE_REJECT);
  gtk_dialog_add_button (GTK_DIALOG (dialog), _("_Keep"), GTK_RESPONSE_CANCEL);
  gtk_dialog_set_default_response (GTK_DIALOG (dialog), GTK_RESPONSE_CANCEL);
  g_object_set_data_full (G_OBJECT (dialog), "location", g_object_ref (item->location), g_object_unref);
  g_signal_connect_data (dialog, "response", G_CALLBACK (thunar_shelf_missing_response),
                         g_object_ref (shelf->model), (GClosureNotify) (void (*) (void)) g_object_unref, 0);
  gtk_window_present (GTK_WINDOW (dialog));
}



static void
thunar_shelf_tile_clicked (ThunarShelf *shelf,
                           gboolean     open_in_tab,
                           GtkWidget   *tile)
{
  ThunarShelfItem *item = thunar_shelf_get_item (tile);

  /* the icons do not stay pressed */
  if (!gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (tile)))
    return;
  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (tile), FALSE);

  if (item->file == NULL)
    {
      shelf->sought_item = item;
      shelf->sought_in_tab = open_in_tab;
      thunar_shelf_model_find_missing (shelf->model);
    }
  else
    {
      thunar_shelf_open_file (THUNAR_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (shelf))), item->file, open_in_tab);
    }
}



static void
thunar_shelf_file_mounted (ThunarBrowser *browser,
                           ThunarFile    *file,
                           ThunarFile    *target_file,
                           GError        *error,
                           gpointer       open_in_tab)
{
  /* the window was closed during the mount */
  if (thunar_window_get_view (THUNAR_WINDOW (browser)) == NULL)
    return;

  if (error != NULL)
    thunar_dialogs_show_error (browser, error, _("Failed to open \"%s\""), thunar_file_get_display_name (file));
  else
    thunar_shelf_open_file (THUNAR_WINDOW (browser), target_file, GPOINTER_TO_INT (open_in_tab));
}



static void
thunar_shelf_open_file (ThunarWindow *window,
                        ThunarFile   *file,
                        gboolean      open_in_tab)
{
  g_autoptr (ThunarFile) parent = NULL;
  GtkWidget *view = thunar_window_get_view (window);

  /* what it is can only be told when it is mounted */
  if (!thunar_file_is_mounted (file))
    {
      thunar_browser_poke_file (THUNAR_BROWSER (window), file, window, thunar_shelf_file_mounted, GINT_TO_POINTER (open_in_tab));
      return;
    }

  if (thunar_file_is_directory (file))
    {
      if (open_in_tab)
        thunar_navigator_open_new_tab (THUNAR_NAVIGATOR (view), file);
      else
        thunar_standard_view_show_contents (THUNAR_STANDARD_VIEW (view), file);
      return;
    }

  /* a file is shown selected in its folder */
  parent = thunar_file_get_parent (file, NULL);
  if (parent != NULL)
    {
      thunar_standard_view_show_contents (THUNAR_STANDARD_VIEW (view), parent);

      /* the folder may have a view of its own */
      thunar_view_scroll_to_file (THUNAR_VIEW (thunar_window_get_view (window)), file, TRUE, FALSE, 0.0f, 0.0f);
    }
}



static gboolean
thunar_shelf_tile_button_press_event (ThunarShelf    *shelf,
                                      GdkEventButton *event,
                                      GtkWidget      *tile)
{
  ThunarShelfItem *item = thunar_shelf_get_item (tile);
  GList            files = { .data = item->file };

  if (event->type != GDK_2BUTTON_PRESS || event->button != 1 || item->file == NULL
      || !thunar_file_is_mounted (item->file) || thunar_file_is_directory (item->file))
    return FALSE;

  /* the action manager takes no files without a folder */
  thunar_navigator_set_current_directory (THUNAR_NAVIGATOR (shelf->action_mgr),
                                          thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (thunar_shelf_get_view (shelf))), FALSE);
  g_object_set (shelf->action_mgr, "selected-files", &files, NULL);
  thunar_action_manager_activate_selected_files (shelf->action_mgr, THUNAR_ACTION_MANAGER_CHANGE_DIRECTORY, NULL, TRUE);
  return TRUE;
}



static void
thunar_shelf_remove_tile (GtkWidget *tile)
{
  g_autoptr (ThunarShelfModel) model = thunar_shelf_model_get ();

  thunar_shelf_model_remove (model, thunar_shelf_get_item (tile));
}



static gboolean
thunar_shelf_tile_popup_menu (ThunarShelf *shelf,
                              GtkWidget   *tile)
{
  ThunarShelfItem *item = thunar_shelf_get_item (tile);
  GtkMenu         *menu;
  GtkWidget       *menu_item;

  if (item->file != NULL)
    {
      menu = thunar_location_button_create_menu (THUNAR_LOCATION_BUTTON (tile), shelf->action_mgr,
                                                 thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (thunar_shelf_get_view (shelf))));
      menu_item = gtk_separator_menu_item_new ();
      gtk_menu_shell_append (GTK_MENU_SHELL (menu), menu_item);
    }
  else
    {
      menu = GTK_MENU (gtk_menu_new ());
    }

  menu_item = gtk_menu_item_new_with_mnemonic (_("_Remove from Shelf"));
  g_signal_connect_object (menu_item, "activate", G_CALLBACK (thunar_shelf_remove_tile), tile, G_CONNECT_SWAPPED);
  gtk_menu_shell_append (GTK_MENU_SHELL (menu), menu_item);
  gtk_widget_show_all (GTK_WIDGET (menu));

  thunar_gtk_menu_run (menu);
  return TRUE;
}



/* Delete takes the favorite away, Control and an arrow move it */
static gboolean
thunar_shelf_tile_key_press_event (ThunarShelf *shelf,
                                   GdkEventKey *event,
                                   GtkWidget   *tile)
{
  ThunarShelfItem *item = thunar_shelf_get_item (tile);
  GdkModifierType  modifiers = event->state & gtk_accelerator_get_default_mod_mask ();
  gint             forward = gtk_widget_get_direction (tile) == GTK_TEXT_DIR_RTL ? -1 : 1;
  gint             offset = 0;

  if (event->keyval == GDK_KEY_Delete || event->keyval == GDK_KEY_KP_Delete)
    {
      gtk_widget_child_focus (GTK_WIDGET (shelf->cells), GTK_DIR_TAB_BACKWARD);
      thunar_shelf_remove_tile (tile);
      return TRUE;
    }

  if (modifiers != GDK_CONTROL_MASK)
    return FALSE;

  if (event->keyval == GDK_KEY_Left)
    offset = -forward;
  else if (event->keyval == GDK_KEY_Right)
    offset = forward;
  else if (event->keyval == GDK_KEY_Up)
    offset = -shelf->cells->n_columns;
  else if (event->keyval == GDK_KEY_Down)
    offset = shelf->cells->n_columns;
  else
    return FALSE;

  if ((gint) item->cell + offset >= 0)
    thunar_shelf_model_move (shelf->model, item, item->cell + offset);
  return TRUE;
}



/* An icon dragged off the shelf and dropped on nothing leaves it. The file
 * stays: only the reference is gone. */
static gboolean
thunar_shelf_tile_drag_failed (ThunarShelf    *shelf,
                               GdkDragContext *context,
                               GtkDragResult   result,
                               GtkWidget      *tile)
{
  if (result != GTK_DRAG_RESULT_NO_TARGET)
    return FALSE;

  thunar_shelf_remove_tile (tile);
  return TRUE;
}



static void
thunar_shelf_tile_drag_data_get (ThunarShelf      *shelf,
                                 GdkDragContext   *context,
                                 GtkSelectionData *selection_data,
                                 guint             info,
                                 guint             timestamp,
                                 GtkWidget        *tile)
{
  ThunarShelfItem *item = thunar_shelf_get_item (tile);

  /* a favorite which is missing can still be put in another cell */
  if (item->file == NULL)
    {
      g_autofree gchar *uri = g_file_get_uri (item->location);
      gchar            *uris[] = { uri, NULL };
      gtk_selection_data_set_uris (selection_data, uris);
    }
}



static GtkWidget *
thunar_shelf_create_tile (ThunarShelf     *shelf,
                          ThunarShelfItem *item)
{
  GtkWidget *tile = thunar_location_button_new ();

  thunar_location_button_set_icon_size (THUNAR_LOCATION_BUTTON (tile), ICON_SIZE);
  g_object_set_data (G_OBJECT (tile), "shelf-item", item);
  g_signal_connect_swapped (tile, "location-button-clicked", G_CALLBACK (thunar_shelf_tile_clicked), shelf);
  g_signal_connect_swapped (tile, "button-press-event", G_CALLBACK (thunar_shelf_tile_button_press_event), shelf);
  g_signal_connect_swapped (tile, "key-press-event", G_CALLBACK (thunar_shelf_tile_key_press_event), shelf);
  g_signal_connect_swapped (tile, "popup-menu", G_CALLBACK (thunar_shelf_tile_popup_menu), shelf);
  g_signal_connect_swapped (tile, "drag-failed", G_CALLBACK (thunar_shelf_tile_drag_failed), shelf);
  g_signal_connect_swapped (tile, "drag-data-get", G_CALLBACK (thunar_shelf_tile_drag_data_get), shelf);
  gtk_layout_put (GTK_LAYOUT (shelf->cells), tile, 0, 0);
  gtk_widget_show (tile);

  return tile;
}



static void
thunar_shelf_update_tile (GtkWidget *tile)
{
  ThunarShelfItem *item = thunar_shelf_get_item (tile);
  GtkStyleContext *context = gtk_widget_get_style_context (tile);

  if (item->file != NULL)
    {
      gtk_style_context_remove_class (context, "unavailable");
      thunar_location_button_set_file (THUNAR_LOCATION_BUTTON (tile), item->file);
    }
  else
    {
      g_autofree gchar *name = thunar_g_file_get_display_name (item->location);

      thunar_location_button_set_placeholder (THUNAR_LOCATION_BUTTON (tile), item->lookup != NULL ? "folder" : "dialog-question", name);
      if (item->lookup == NULL)
        gtk_style_context_add_class (context, "unavailable");
    }
}



/* Room for eleven letters of the font and for the tallest icon with its name */
static void
thunar_shelf_update_cell_size (ThunarShelf *shelf)
{
  g_autoptr (GList) children = gtk_container_get_children (GTK_CONTAINER (shelf->cells));
  PangoFontMetrics *metrics = pango_context_get_metrics (gtk_widget_get_pango_context (GTK_WIDGET (shelf)), NULL, NULL);

  shelf->cells->cell_width = MAX (MINIMUM_CELL_WIDTH, PANGO_PIXELS (11 * pango_font_metrics_get_approximate_char_width (metrics)));
  pango_font_metrics_unref (metrics);
  shelf->cells->cell_height = MINIMUM_CELL_HEIGHT;
  for (GList *lp = children; lp != NULL; lp = lp->next)
    {
      gint natural;

      gtk_widget_get_preferred_height (lp->data, NULL, &natural);
      shelf->cells->cell_height = MAX (shelf->cells->cell_height, natural);
    }

  gtk_widget_set_visible (shelf->scrolled_window, shelf->n_rows > 0);
  gtk_widget_set_size_request (shelf->scrolled_window, -1, shelf->n_rows * shelf->cells->cell_height);
  gtk_widget_queue_resize (GTK_WIDGET (shelf->cells));
}



static void
thunar_shelf_style_updated (GtkWidget *widget)
{
  (*GTK_WIDGET_CLASS (thunar_shelf_parent_class)->style_updated) (widget);

  if (THUNAR_SHELF (widget)->cells != NULL)
    thunar_shelf_update_cell_size (THUNAR_SHELF (widget));
}



/* Makes the icons match the favorites */
static void
thunar_shelf_update (ThunarShelf *shelf)
{
  GPtrArray             *items = thunar_shelf_model_get_items (shelf->model);
  g_autoptr (GHashTable) tiles = g_hash_table_new (NULL, NULL);
  g_autoptr (GList)      children = gtk_container_get_children (GTK_CONTAINER (shelf->cells));
  ThunarShelfItem       *sought_item = shelf->sought_item;

  for (GList *lp = children; lp != NULL; lp = lp->next)
    if (g_ptr_array_find (items, thunar_shelf_get_item (lp->data), NULL))
      g_hash_table_insert (tiles, thunar_shelf_get_item (lp->data), lp->data);
    else
      gtk_widget_destroy (lp->data);

  for (guint n = 0; n < items->len; ++n)
    {
      ThunarShelfItem *item = g_ptr_array_index (items, n);
      GtkWidget       *tile = g_hash_table_lookup (tiles, item);

      thunar_shelf_update_tile (tile != NULL ? tile : thunar_shelf_create_tile (shelf, item));
    }

  thunar_shelf_update_cell_size (shelf);

  if (sought_item != NULL && !g_ptr_array_find (items, sought_item, NULL))
    {
      shelf->sought_item = NULL;
    }
  else if (sought_item != NULL && sought_item->lookup == NULL)
    {
      shelf->sought_item = NULL;
      if (sought_item->file != NULL)
        thunar_shelf_open_file (THUNAR_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (shelf))), sought_item->file, shelf->sought_in_tab);
      else
        thunar_shelf_show_missing (shelf, sought_item);
    }
}



static void
thunar_shelf_clear_drop (ThunarShelf *shelf)
{
  g_clear_pointer (&shelf->drop_locations, thunar_g_list_free_full);
  g_clear_pointer (&shelf->cells->drop_icon, cairo_surface_destroy);
  thunar_shelf_cells_set_drop_cell (shelf->cells, -1);
}



/* Tells the source whether the cell under the pointer takes what it drags */
static void
thunar_shelf_update_drop (ThunarShelf    *shelf,
                          GdkDragContext *context,
                          guint           timestamp)
{
  GdkDragAction actions = gdk_drag_context_get_actions (context);
  GdkDragAction action = 0;

  /* no action touches the files, a link says it best */
  if (shelf->drop_locations != NULL && shelf->cells->drop_cell >= 0)
    action = (actions & GDK_ACTION_LINK) != 0 ? GDK_ACTION_LINK : gdk_drag_context_get_suggested_action (context);

  gdk_drag_status (context, action, timestamp);
}



/* The icon of the first dragged file. Files dragged inside of the file
 * manager are known already; others show an ordinary file. */
static cairo_surface_t *
thunar_shelf_load_drop_icon (ThunarShelf *shelf)
{
  g_autoptr (ThunarFile)        file = thunar_file_cache_lookup (shelf->drop_locations->data);
  g_autoptr (ThunarIconFactory) icon_factory = NULL;
  g_autoptr (GdkPixbuf)         icon = NULL;
  GtkWidget                    *widget = GTK_WIDGET (shelf);
  GtkIconTheme                 *icon_theme = gtk_icon_theme_get_for_screen (gtk_widget_get_screen (widget));
  gint                          scale_factor = gtk_widget_get_scale_factor (widget);

  if (file == NULL)
    return gtk_icon_theme_load_surface (icon_theme, "text-x-generic", ICON_SIZE, scale_factor, gtk_widget_get_window (widget),
                                        GTK_ICON_LOOKUP_FORCE_SIZE, NULL);

  icon_factory = thunar_icon_factory_get_for_icon_theme (icon_theme);
  icon = thunar_icon_factory_load_file_icon (icon_factory, file, THUNAR_FILE_ICON_STATE_DEFAULT, ICON_SIZE, scale_factor,
                                             FALSE, gtk_widget_get_style_context (widget));
  return icon != NULL ? gdk_cairo_surface_create_from_pixbuf (icon, scale_factor, gtk_widget_get_window (widget)) : NULL;
}



static gboolean
thunar_shelf_drag_motion (ThunarShelf    *shelf,
                          GdkDragContext *context,
                          gint            x,
                          gint            y,
                          guint           timestamp,
                          GtkWidget      *cells)
{
  ThunarShelfItem *item = thunar_shelf_get_item (gtk_drag_get_source_widget (context));
  gint             cell = thunar_shelf_cells_get_cell_at (shelf->cells, x, y);

  if (gtk_drag_dest_find_target (cells, context, NULL) == GDK_NONE)
    return FALSE;

  /* only a favorite changes places with another */
  if (cell >= 0 && item == NULL && thunar_shelf_model_get_item_at (shelf->model, cell) != NULL)
    cell = -1;
  thunar_shelf_cells_set_drop_cell (shelf->cells, cell);

  if (shelf->drop_locations == NULL)
    gtk_drag_get_data (cells, context, gdk_atom_intern_static_string ("text/uri-list"), timestamp);
  thunar_shelf_update_drop (shelf, context, timestamp);
  return TRUE;
}



static gboolean
thunar_shelf_drag_drop (ThunarShelf    *shelf,
                        GdkDragContext *context,
                        gint            x,
                        gint            y,
                        guint           timestamp,
                        GtkWidget      *cells)
{
  if (gtk_drag_dest_find_target (cells, context, NULL) == GDK_NONE)
    return FALSE;

  /* "drag-leave" comes before the data and forgets the cell */
  shelf->drop_occurred = TRUE;
  gtk_drag_get_data (cells, context, gdk_atom_intern_static_string ("text/uri-list"), timestamp);
  return TRUE;
}



static void
thunar_shelf_drag_data_received (ThunarShelf      *shelf,
                                 GdkDragContext   *context,
                                 gint              x,
                                 gint              y,
                                 GtkSelectionData *selection_data,
                                 guint             info,
                                 guint             timestamp,
                                 GtkWidget        *cells)
{
  ThunarShelfItem *item = thunar_shelf_get_item (gtk_drag_get_source_widget (context));
  gint             cell;

  /* the address of a Firefox image is not needed, and a source may have no file to give */
  thunar_dnd_update_file_list (context, selection_data, &shelf->drop_locations);
  if (shelf->drop_locations == NULL)
    {
      if (shelf->drop_occurred)
        gtk_drag_finish (context, FALSE, FALSE, timestamp);
      shelf->drop_occurred = FALSE;
      return;
    }

  if (!shelf->drop_occurred)
    {
      g_clear_pointer (&shelf->cells->drop_icon, cairo_surface_destroy);
      shelf->cells->drop_icon = thunar_shelf_load_drop_icon (shelf);
      gtk_widget_queue_draw (cells);
      thunar_shelf_update_drop (shelf, context, timestamp);
      return;
    }

  shelf->drop_occurred = FALSE;
  cell = thunar_shelf_cells_get_cell_at (shelf->cells, x, y);
  if (cell >= 0 && item != NULL)
    thunar_shelf_model_move (shelf->model, item, cell);
  else if (cell >= 0)
    thunar_shelf_model_add (shelf->model, shelf->drop_locations, cell);

  /* never ask the source to delete what it dragged */
  gtk_drag_finish (context, cell >= 0, FALSE, timestamp);
  thunar_shelf_clear_drop (shelf);
}



static void
thunar_shelf_drag_leave (ThunarShelf    *shelf,
                         GdkDragContext *context,
                         guint           timestamp,
                         GtkWidget      *cells)
{
  thunar_shelf_clear_drop (shelf);
}



gint
thunar_shelf_get_rows (ThunarShelf *shelf)
{
  return shelf->n_rows;
}



/* Shows that many rows of the shelf, none hides it */
void
thunar_shelf_set_rows (ThunarShelf *shelf,
                       gint         n_rows)
{
  g_autoptr (ThunarPreferences) preferences = thunar_preferences_get ();

  n_rows = CLAMP (n_rows, 0, MAXIMUM_ROWS);
  if (n_rows != shelf->n_rows)
    {
      shelf->n_rows = n_rows;
      thunar_shelf_update_cell_size (shelf);
      g_object_set (preferences, "last-shelf-rows", n_rows, NULL);
    }
}



static gboolean
thunar_shelf_divider_event (ThunarShelf *shelf,
                            GdkEvent    *event,
                            GtkWidget   *divider)
{
  gdouble y;
  gint    offset, half = shelf->cells->cell_height / 2;

  if (!gdk_event_get_root_coords (event, NULL, &y))
    return FALSE;

  switch (event->type)
    {
    case GDK_BUTTON_PRESS:
      if (event->button.button != 1)
        return FALSE;
      shelf->resize_start = y;
      shelf->resize_rows = shelf->n_rows;
      return TRUE;

    case GDK_MOTION_NOTIFY:
      if ((event->motion.state & GDK_BUTTON1_MASK) == 0)
        return FALSE;
      /* whole rows, the nearest to the pointer */
      offset = y - shelf->resize_start;
      offset += offset < 0 ? -half : half;
      thunar_shelf_set_rows (shelf, shelf->resize_rows + offset / shelf->cells->cell_height);
      return TRUE;

    default:
      return FALSE;
    }
}



static void
thunar_shelf_divider_realize (GtkWidget *divider)
{
  g_autoptr (GdkCursor) cursor = gdk_cursor_new_from_name (gtk_widget_get_display (divider), "row-resize");

  gdk_window_set_cursor (gtk_widget_get_window (divider), cursor);
}



static void
thunar_shelf_init (ThunarShelf *shelf)
{
  g_autoptr (ThunarPreferences) preferences = thunar_preferences_get ();
  GtkWidget                    *cells = g_object_new (THUNAR_TYPE_SHELF_CELLS, NULL);
  GtkWidget                    *divider = gtk_event_box_new ();

  gtk_orientable_set_orientation (GTK_ORIENTABLE (shelf), GTK_ORIENTATION_VERTICAL);

  shelf->cells = THUNAR_SHELF_CELLS (cells);
  gtk_style_context_add_class (gtk_widget_get_style_context (cells), "shelf-cells");
  atk_object_set_name (gtk_widget_get_accessible (cells), _("Shelf"));

  shelf->scrolled_window = gtk_scrolled_window_new (NULL, NULL);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (shelf->scrolled_window), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_container_add (GTK_CONTAINER (shelf->scrolled_window), cells);
  gtk_box_pack_start (GTK_BOX (shelf), shelf->scrolled_window, FALSE, FALSE, 0);
  gtk_widget_show_all (shelf->scrolled_window);

  gtk_drag_dest_set (cells, 0, drop_targets, G_N_ELEMENTS (drop_targets), GDK_ACTION_COPY | GDK_ACTION_MOVE | GDK_ACTION_LINK);
  g_signal_connect_swapped (cells, "drag-motion", G_CALLBACK (thunar_shelf_drag_motion), shelf);
  g_signal_connect_swapped (cells, "drag-leave", G_CALLBACK (thunar_shelf_drag_leave), shelf);
  g_signal_connect_swapped (cells, "drag-drop", G_CALLBACK (thunar_shelf_drag_drop), shelf);
  g_signal_connect_swapped (cells, "drag-data-received", G_CALLBACK (thunar_shelf_drag_data_received), shelf);

  /* the divider tells about the folder below, as the free space of the
   * File Viewer */
  shelf->status_label = gtk_label_new (NULL);
  gtk_widget_set_halign (shelf->status_label, GTK_ALIGN_START);
  gtk_label_set_ellipsize (GTK_LABEL (shelf->status_label), PANGO_ELLIPSIZE_END);
  gtk_style_context_add_class (gtk_widget_get_style_context (divider), "shelf-divider");
  gtk_widget_add_events (divider, GDK_BUTTON_PRESS_MASK | GDK_BUTTON1_MOTION_MASK);
  gtk_container_add (GTK_CONTAINER (divider), shelf->status_label);
  gtk_box_pack_start (GTK_BOX (shelf), divider, FALSE, FALSE, 0);
  gtk_widget_show_all (divider);
  g_signal_connect_swapped (divider, "event", G_CALLBACK (thunar_shelf_divider_event), shelf);
  g_signal_connect (divider, "realize", G_CALLBACK (thunar_shelf_divider_realize), NULL);

  shelf->action_mgr = g_object_new (THUNAR_TYPE_ACTION_MANAGER, "widget", GTK_WIDGET (shelf), NULL);
  g_signal_connect_swapped (shelf->action_mgr, "change-directory", G_CALLBACK (thunar_shelf_change_directory), shelf);
  g_signal_connect_swapped (shelf->action_mgr, "open-new-tab", G_CALLBACK (thunar_shelf_open_new_tab), shelf);

  shelf->model = thunar_shelf_model_get ();
  g_signal_connect_swapped (shelf->model, "changed", G_CALLBACK (thunar_shelf_update), shelf);
  g_object_get (preferences, "last-shelf-rows", &shelf->n_rows, NULL);
  thunar_shelf_update (shelf);
}



static void
thunar_shelf_dispose (GObject *object)
{
  ThunarShelf *shelf = THUNAR_SHELF (object);

  if (shelf->model != NULL)
    {
      g_signal_handlers_disconnect_by_data (shelf->model, shelf);
      g_clear_object (&shelf->model);
    }
  g_clear_object (&shelf->action_mgr);
  g_clear_pointer (&shelf->drop_locations, thunar_g_list_free_full);

  (*G_OBJECT_CLASS (thunar_shelf_parent_class)->dispose) (object);
}



GtkWidget *
thunar_shelf_new (void)
{
  return g_object_new (THUNAR_TYPE_SHELF, NULL);
}



/* The label for the status of the view */
GtkWidget *
thunar_shelf_get_status_label (ThunarShelf *shelf)
{
  return shelf->status_label;
}
