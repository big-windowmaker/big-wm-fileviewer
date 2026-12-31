/* vi:set et ai sw=2 sts=2 ts=2: */
/*-
 * Copyright (c) 2005-2006 Benedikt Meurer <benny@xfce.org>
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

#include "thunar/thunar-column-pane.h"

#include "thunar/thunar-action-manager.h"
#include "thunar/thunar-gobject-extensions.h"
#include "thunar/thunar-gtk-extensions.h"
#include "thunar/thunar-icon-list.h"
#include "thunar/thunar-private.h"
#include "thunar/thunar-tree-view-model.h"
#include "thunar/thunar-window.h"

#include <gdk/gdkkeysyms.h>
#include <libxfce4ui/libxfce4ui.h>



/* Milliseconds in which a letter still belongs to the name being typed */
#define TYPING_TIME (5000)

/* A longer name is ellipsized in the compact list, which has the width of the longest one */
#define COMPACT_NAME_CHARS (40)

#define ARROW_SIZE (16)



static void
thunar_column_pane_constructed (GObject *object);
static void
thunar_column_pane_finalize (GObject *object);
static gboolean
thunar_column_pane_draw (GtkWidget *widget,
                         cairo_t   *cr);
static GList *
thunar_column_pane_get_selected_items (ThunarStandardView *standard_view);
static void
thunar_column_pane_select_all (ThunarStandardView *standard_view);
static void
thunar_column_pane_unselect_all (ThunarStandardView *standard_view);
static void
thunar_column_pane_selection_invert (ThunarStandardView *standard_view);
static void
thunar_column_pane_select_path (ThunarStandardView *standard_view,
                                GtkTreePath        *path);
static void
thunar_column_pane_set_cursor (ThunarStandardView *standard_view,
                               GtkTreePath        *path,
                               gboolean            start_editing);
static void
thunar_column_pane_scroll_to_path (ThunarStandardView *standard_view,
                                   GtkTreePath        *path,
                                   gboolean            use_align,
                                   gfloat              row_align,
                                   gfloat              col_align);
static GtkTreePath *
thunar_column_pane_get_path_at_pos (ThunarStandardView *standard_view,
                                    gint                x,
                                    gint                y);
static gboolean
thunar_column_pane_get_visible_range (ThunarStandardView *standard_view,
                                      GtkTreePath       **start_path,
                                      GtkTreePath       **end_path);
static void
thunar_column_pane_highlight_path (ThunarStandardView *standard_view,
                                   GtkTreePath        *path);
static void
thunar_column_pane_queue_redraw (ThunarStandardView *standard_view);
static void
thunar_column_pane_block_selection (ThunarStandardView *standard_view);
static void
thunar_column_pane_unblock_selection (ThunarStandardView *standard_view);
static void
thunar_column_pane_load_error (ThunarStandardView *standard_view,
                               const GError       *error);
static void
thunar_column_pane_notify_loading (ThunarColumnPane *pane);
static void
thunar_column_pane_zoom_level_changed (ThunarColumnPane *pane);
static void
thunar_column_pane_arrow_data_func (GtkCellLayout   *layout,
                                    GtkCellRenderer *renderer,
                                    GtkTreeModel    *model,
                                    GtkTreeIter     *iter,
                                    gpointer         data);
static gboolean
thunar_column_pane_button_press_event (GtkWidget        *view,
                                       GdkEventButton   *event,
                                       ThunarColumnPane *pane);
static gboolean
thunar_column_pane_button_release_event (GtkWidget        *view,
                                         GdkEventButton   *event,
                                         ThunarColumnPane *pane);
static gboolean
thunar_column_pane_key_press_event (GtkWidget        *view,
                                    GdkEventKey      *event,
                                    ThunarColumnPane *pane);



enum
{
  PRESSED,
  RELEASED,
  STEP,
  ACTIVATE_SELECTION,
  LAST_SIGNAL,
};

struct _ThunarColumnPane
{
  ThunarStandardView __parent__;

  /* one of them shows the files: the list with a file per line, or the compact
   * one, which goes on to the side */
  GtkTreeView  *tree_view;
  XfceIconView *icon_view;

  GtkCellRenderer *arrow_renderer;

  /* a button went down on a file and is not up yet */
  gboolean pressed;

  /* files were dropped here and are not all received */
  gboolean dropped;

  /* GtkTreeView may not change the selection */
  gboolean frozen;

  /* the beginning of the name being typed, and the time of its last letter */
  GString *typed;
  guint32  typed_time;

  /* why the folder could not be listed, shown in place of its files */
  gchar *message;
};

static guint pane_signals[LAST_SIGNAL];



G_DEFINE_FINAL_TYPE (ThunarColumnPane, thunar_column_pane, THUNAR_TYPE_STANDARD_VIEW)



static void
thunar_column_pane_class_init (ThunarColumnPaneClass *klass)
{
  ThunarStandardViewClass *thunarstandard_view_class = THUNAR_STANDARD_VIEW_CLASS (klass);

  G_OBJECT_CLASS (klass)->constructed = thunar_column_pane_constructed;
  G_OBJECT_CLASS (klass)->finalize = thunar_column_pane_finalize;

  GTK_WIDGET_CLASS (klass)->draw = thunar_column_pane_draw;

  thunarstandard_view_class->get_selected_items = thunar_column_pane_get_selected_items;
  thunarstandard_view_class->select_all = thunar_column_pane_select_all;
  thunarstandard_view_class->unselect_all = thunar_column_pane_unselect_all;
  thunarstandard_view_class->selection_invert = thunar_column_pane_selection_invert;
  thunarstandard_view_class->select_path = thunar_column_pane_select_path;
  thunarstandard_view_class->set_cursor = thunar_column_pane_set_cursor;
  thunarstandard_view_class->scroll_to_path = thunar_column_pane_scroll_to_path;
  thunarstandard_view_class->get_path_at_pos = thunar_column_pane_get_path_at_pos;
  thunarstandard_view_class->get_visible_range = thunar_column_pane_get_visible_range;
  thunarstandard_view_class->highlight_path = thunar_column_pane_highlight_path;
  thunarstandard_view_class->queue_redraw = thunar_column_pane_queue_redraw;
  thunarstandard_view_class->block_selection = thunar_column_pane_block_selection;
  thunarstandard_view_class->unblock_selection = thunar_column_pane_unblock_selection;
  thunarstandard_view_class->load_error = thunar_column_pane_load_error;
  thunarstandard_view_class->zoom_level_property_name = "last-columns-view-zoom-level";

  /* before a button press changes anything; TRUE when there is nothing left to do for it */
  pane_signals[PRESSED] =
  g_signal_new ("pressed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0,
                g_signal_accumulator_true_handled, NULL, NULL,
                G_TYPE_BOOLEAN, 1, GDK_TYPE_EVENT | G_SIGNAL_TYPE_STATIC_SCOPE);

  /* after the button is up, or the drag that took its place has ended */
  pane_signals[RELEASED] =
  g_signal_new ("released", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0,
                NULL, NULL, NULL, G_TYPE_NONE, 0);

  /* an arrow key leaves the files of this column to one side */
  pane_signals[STEP] =
  g_signal_new ("step", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0,
                NULL, NULL, NULL, G_TYPE_NONE, 1, GTK_TYPE_DIRECTION_TYPE);

  pane_signals[ACTIVATE_SELECTION] =
  g_signal_new ("activate-selection", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0,
                NULL, NULL, NULL, G_TYPE_NONE, 0);
}



static void
thunar_column_pane_row_deleted (GtkTreeModel     *model,
                                GtkTreePath      *path,
                                ThunarColumnPane *pane)
{
  /* it would select the row after a deleted one, and that opens the folder */
  pane->frozen = TRUE;
}



static void
thunar_column_pane_thaw (ThunarColumnPane *pane)
{
  pane->frozen = FALSE;
}



static gboolean
thunar_column_pane_can_select (GtkTreeSelection *selection,
                               GtkTreeModel     *model,
                               GtkTreePath      *path,
                               gboolean          selected,
                               gpointer          user_data)
{
  return !THUNAR_COLUMN_PANE (user_data)->frozen;
}



static void
thunar_column_pane_row_activated (ThunarColumnPane *pane,
                                  GtkTreePath      *path)
{
  /* a folder with a view of its own replaces this one when it is selected */
  g_object_ref (pane);
  thunar_column_pane_select_path (THUNAR_STANDARD_VIEW (pane), path);
  g_signal_emit (pane, pane_signals[ACTIVATE_SELECTION], 0);
  g_object_unref (pane);
}



static gboolean
thunar_column_pane_select_cursor_row (ThunarColumnPane *pane,
                                      gboolean          editing,
                                      GtkWidget        *tree_view)
{
  /* the default handler reduces the selection to the row of the cursor */
  g_signal_stop_emission_by_name (tree_view, "select-cursor-row");
  g_signal_emit (pane, pane_signals[ACTIVATE_SELECTION], 0);
  return TRUE;
}



/* Return and Space, which would open just the file of the cursor */
static gboolean
thunar_column_pane_activate_cursor_item (ThunarColumnPane *pane,
                                         GtkWidget        *icon_view)
{
  g_signal_stop_emission_by_name (icon_view, "activate-cursor-item");
  g_signal_emit (pane, pane_signals[ACTIVATE_SELECTION], 0);
  return TRUE;
}



static void
thunar_column_pane_released (ThunarColumnPane *pane)
{
  pane->pressed = FALSE;
  g_signal_emit (pane, pane_signals[RELEASED], 0);
}



static void
thunar_column_pane_grab_notify (ThunarColumnPane *pane,
                                gboolean          was_grabbed)
{
  /* a menu or a drag takes the release */
  if (!was_grabbed && pane->pressed)
    thunar_column_pane_released (pane);
}



/* The files of a drop come later, to the view which it was made on */
static gboolean
thunar_column_pane_drag_drop (ThunarColumnPane *pane)
{
  pane->dropped = TRUE;
  return FALSE;
}



/* Only reached if the drop was refused, so that no files come */
static gboolean
thunar_column_pane_drag_drop_refused (ThunarColumnPane *pane)
{
  pane->dropped = FALSE;
  return FALSE;
}



static void
thunar_column_pane_drag_data_received (ThunarColumnPane *pane)
{
  if (!pane->dropped)
    return;

  pane->dropped = FALSE;
  thunar_column_pane_released (pane);
}



static void
thunar_column_pane_connect_view (ThunarColumnPane *pane,
                                 GtkWidget        *view)
{
  g_signal_connect (view, "button-press-event", G_CALLBACK (thunar_column_pane_button_press_event), pane);
  g_signal_connect (view, "button-release-event", G_CALLBACK (thunar_column_pane_button_release_event), pane);
  g_signal_connect_swapped (view, "grab-notify", G_CALLBACK (thunar_column_pane_grab_notify), pane);
  g_signal_connect_data (view, "drag-end", G_CALLBACK (thunar_column_pane_released), pane, NULL, G_CONNECT_AFTER | G_CONNECT_SWAPPED);
  g_signal_connect_swapped (view, "drag-drop", G_CALLBACK (thunar_column_pane_drag_drop), pane);
  g_signal_connect_data (view, "drag-drop", G_CALLBACK (thunar_column_pane_drag_drop_refused), pane, NULL, G_CONNECT_AFTER | G_CONNECT_SWAPPED);
  g_signal_connect_data (view, "drag-data-received", G_CALLBACK (thunar_column_pane_drag_data_received), pane, NULL, G_CONNECT_AFTER | G_CONNECT_SWAPPED);
  g_signal_connect (view, "key-press-event", G_CALLBACK (thunar_column_pane_key_press_event), pane);
}



static GtkWidget *
thunar_column_pane_create_tree_view (ThunarColumnPane *pane)
{
  ThunarStandardView *standard_view = THUNAR_STANDARD_VIEW (pane);
  GtkWidget          *tree_view = gtk_tree_view_new ();
  GtkTreeViewColumn  *column;
  GtkTreeSelection   *selection;

  pane->icon_view = NULL;
  pane->tree_view = GTK_TREE_VIEW (tree_view);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (pane), GTK_POLICY_NEVER, GTK_POLICY_ALWAYS);

  gtk_tree_view_set_headers_visible (pane->tree_view, FALSE);
  gtk_tree_view_set_show_expanders (pane->tree_view, FALSE);
  gtk_tree_view_set_enable_search (pane->tree_view, FALSE);
  gtk_tree_view_set_rubber_banding (pane->tree_view, TRUE);
  thunar_column_pane_connect_view (pane, tree_view);
  g_signal_connect_swapped (tree_view, "drag-begin", G_CALLBACK (thunar_column_pane_thaw), pane);
  g_signal_connect_swapped (tree_view, "row-activated", G_CALLBACK (thunar_column_pane_row_activated), pane);
  g_signal_connect_swapped (tree_view, "select-cursor-row", G_CALLBACK (thunar_column_pane_select_cursor_row), pane);

  column = gtk_tree_view_column_new ();
  gtk_tree_view_column_set_sizing (column, GTK_TREE_VIEW_COLUMN_FIXED);
  gtk_tree_view_column_set_expand (column, TRUE);

  g_object_set (standard_view->icon_renderer, "follow-state", FALSE, "rounded-corners", FALSE, NULL);
  gtk_tree_view_column_pack_start (column, standard_view->icon_renderer, FALSE);
  gtk_tree_view_column_set_attributes (column, standard_view->icon_renderer, "file", THUNAR_COLUMN_FILE, NULL);

  g_object_set (standard_view->name_renderer, "rounded-corners", FALSE, "width-chars", -1, NULL);
  gtk_tree_view_column_pack_start (column, standard_view->name_renderer, TRUE);
  gtk_tree_view_column_set_attributes (column, standard_view->name_renderer, "text", THUNAR_COLUMN_NAME, NULL);

  gtk_tree_view_column_pack_end (column, pane->arrow_renderer, FALSE);
  gtk_tree_view_column_set_cell_data_func (column, pane->arrow_renderer, (GtkTreeCellDataFunc) (void (*) (void)) thunar_column_pane_arrow_data_func, NULL, NULL);

  gtk_tree_view_append_column (pane->tree_view, column);
  gtk_tree_view_set_fixed_height_mode (pane->tree_view, TRUE);

  selection = gtk_tree_view_get_selection (pane->tree_view);
  gtk_tree_selection_set_select_function (selection, thunar_column_pane_can_select, pane, NULL);
  gtk_tree_selection_set_mode (selection, GTK_SELECTION_MULTIPLE);

  gtk_widget_show (tree_view);
  return tree_view;
}



static GtkWidget *
thunar_column_pane_create_icon_view (ThunarColumnPane *pane)
{
  ThunarStandardView *standard_view = THUNAR_STANDARD_VIEW (pane);
  GtkWidget          *icon_view = thunar_icon_list_new ();

  pane->tree_view = NULL;
  pane->icon_view = XFCE_ICON_VIEW (icon_view);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (pane), GTK_POLICY_ALWAYS, GTK_POLICY_EXTERNAL);

  xfce_icon_view_set_layout_mode (pane->icon_view, XFCE_ICON_VIEW_LAYOUT_COLS);
  xfce_icon_view_set_orientation (pane->icon_view, GTK_ORIENTATION_HORIZONTAL);
  xfce_icon_view_set_selection_mode (pane->icon_view, GTK_SELECTION_MULTIPLE);
  xfce_icon_view_set_enable_search (pane->icon_view, FALSE);
  xfce_icon_view_set_margin (pane->icon_view, 0);
  xfce_icon_view_set_row_spacing (pane->icon_view, 0);
  thunar_column_pane_connect_view (pane, icon_view);
  g_signal_connect_swapped (icon_view, "item-activated", G_CALLBACK (thunar_column_pane_row_activated), pane);
  g_signal_connect_swapped (icon_view, "activate-cursor-item", G_CALLBACK (thunar_column_pane_activate_cursor_item), pane);

  g_object_set (standard_view->icon_renderer, "follow-state", TRUE, "rounded-corners", TRUE, NULL);
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (icon_view), standard_view->icon_renderer, FALSE);
  gtk_cell_layout_add_attribute (GTK_CELL_LAYOUT (icon_view), standard_view->icon_renderer, "file", THUNAR_COLUMN_FILE);

  g_object_set (standard_view->name_renderer, "rounded-corners", TRUE, "width-chars", COMPACT_NAME_CHARS, NULL);
  gtk_cell_layout_pack_start (GTK_CELL_LAYOUT (icon_view), standard_view->name_renderer, TRUE);
  gtk_cell_layout_add_attribute (GTK_CELL_LAYOUT (icon_view), standard_view->name_renderer, "text", THUNAR_COLUMN_NAME);

  gtk_cell_layout_pack_end (GTK_CELL_LAYOUT (icon_view), pane->arrow_renderer, FALSE);
  gtk_cell_layout_set_cell_data_func (GTK_CELL_LAYOUT (icon_view), pane->arrow_renderer, thunar_column_pane_arrow_data_func, NULL, NULL);

  gtk_widget_show (icon_view);
  return icon_view;
}



/* What tells that the selection changed */
static gpointer
thunar_column_pane_get_selection_source (ThunarColumnPane *pane)
{
  if (pane->icon_view != NULL)
    return pane->icon_view;
  return gtk_tree_view_get_selection (pane->tree_view);
}



static void
thunar_column_pane_connect_selection (ThunarColumnPane *pane)
{
  g_signal_connect_swapped (thunar_column_pane_get_selection_source (pane), pane->icon_view != NULL ? "selection-changed" : "changed",
                            G_CALLBACK (thunar_standard_view_selection_changed), pane);
}



static void
thunar_column_pane_init (ThunarColumnPane *pane)
{
  pane->typed = g_string_new (NULL);

  gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (pane), GTK_SHADOW_NONE);

  pane->arrow_renderer = g_object_ref_sink (gtk_cell_renderer_pixbuf_new ());
  gtk_cell_renderer_set_fixed_size (pane->arrow_renderer, ARROW_SIZE, ARROW_SIZE);
  g_object_set (THUNAR_STANDARD_VIEW (pane)->name_renderer, "xalign", 0.0, "ellipsize", PANGO_ELLIPSIZE_MIDDLE, NULL);

  gtk_container_add (GTK_CONTAINER (pane), thunar_column_pane_create_icon_view (pane));
  thunar_column_pane_connect_selection (pane);

  g_object_set (pane, "model-type", THUNAR_TYPE_TREE_VIEW_MODEL, NULL);

  /* the first handler runs before the one of the tree view, which gets the model later */
  g_signal_connect (THUNAR_STANDARD_VIEW (pane)->model, "row-deleted", G_CALLBACK (thunar_column_pane_row_deleted), pane);
  g_signal_connect_data (THUNAR_STANDARD_VIEW (pane)->model, "row-deleted", G_CALLBACK (thunar_column_pane_thaw), pane, NULL, G_CONNECT_AFTER | G_CONNECT_SWAPPED);

  g_signal_connect (pane, "notify::zoom-level", G_CALLBACK (thunar_column_pane_zoom_level_changed), NULL);
  g_signal_connect (pane, "notify::loading", G_CALLBACK (thunar_column_pane_notify_loading), NULL);

  gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (pane)), "column-pane");
}



static void
thunar_column_pane_constructed (GObject *object)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (object);

  g_signal_connect_object (THUNAR_STANDARD_VIEW (pane)->model, "row-changed",
                           G_CALLBACK (gtk_widget_queue_draw), pane, G_CONNECT_SWAPPED);

  (*G_OBJECT_CLASS (thunar_column_pane_parent_class)->constructed) (object);
}



static void
thunar_column_pane_finalize (GObject *object)
{
  g_object_unref (THUNAR_COLUMN_PANE (object)->arrow_renderer);
  g_free (THUNAR_COLUMN_PANE (object)->message);
  g_string_free (THUNAR_COLUMN_PANE (object)->typed, TRUE);

  (*G_OBJECT_CLASS (thunar_column_pane_parent_class)->finalize) (object);
}



static gboolean
thunar_column_pane_draw (GtkWidget *widget,
                         cairo_t   *cr)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (widget);
  GtkWidget        *view = gtk_bin_get_child (GTK_BIN (pane));
  PangoLayout      *layout;
  gint              x, y;

  (*GTK_WIDGET_CLASS (thunar_column_pane_parent_class)->draw) (widget, cr);

  if (pane->message != NULL)
    {
      gtk_widget_translate_coordinates (view, widget, 0, 0, &x, &y);
      layout = gtk_widget_create_pango_layout (view, pane->message);
      pango_layout_set_width (layout, MAX (gtk_widget_get_allocated_width (view) - 16, 1) * PANGO_SCALE);
      pango_layout_set_wrap (layout, PANGO_WRAP_WORD_CHAR);
      gtk_render_layout (gtk_widget_get_style_context (view), cr, x + 8, y + 8, layout);
      g_object_unref (layout);
    }

  return FALSE;
}



static GList *
thunar_column_pane_get_selected_items (ThunarStandardView *standard_view)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    return xfce_icon_view_get_selected_items (pane->icon_view);
  return gtk_tree_selection_get_selected_rows (gtk_tree_view_get_selection (pane->tree_view), NULL);
}



static void
thunar_column_pane_select_all (ThunarStandardView *standard_view)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    xfce_icon_view_select_all (pane->icon_view);
  else
    gtk_tree_selection_select_all (gtk_tree_view_get_selection (pane->tree_view));
}



static void
thunar_column_pane_unselect_all (ThunarStandardView *standard_view)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    xfce_icon_view_unselect_all (pane->icon_view);
  else
    gtk_tree_selection_unselect_all (gtk_tree_view_get_selection (pane->tree_view));
}



static void
thunar_column_pane_selection_invert (ThunarStandardView *standard_view)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);
  GtkTreeSelection *selection;
  GList            *paths;

  if (pane->icon_view != NULL)
    {
      xfce_icon_view_selection_invert (pane->icon_view);
      return;
    }

  selection = gtk_tree_view_get_selection (pane->tree_view);
  paths = gtk_tree_selection_get_selected_rows (selection, NULL);

  thunar_column_pane_block_selection (standard_view);
  gtk_tree_selection_select_all (selection);
  for (GList *lp = paths; lp != NULL; lp = lp->next)
    gtk_tree_selection_unselect_path (selection, lp->data);
  thunar_column_pane_unblock_selection (standard_view);

  g_list_free_full (paths, (GDestroyNotify) gtk_tree_path_free);
  thunar_standard_view_selection_changed (standard_view);
}



static void
thunar_column_pane_select_path (ThunarStandardView *standard_view,
                                GtkTreePath        *path)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    xfce_icon_view_select_path (pane->icon_view, path);
  else
    gtk_tree_selection_select_path (gtk_tree_view_get_selection (pane->tree_view), path);
}



static gboolean
thunar_column_pane_path_is_selected (ThunarColumnPane *pane,
                                     GtkTreePath      *path)
{
  if (pane->icon_view != NULL)
    return xfce_icon_view_path_is_selected (pane->icon_view, path);
  return gtk_tree_selection_path_is_selected (gtk_tree_view_get_selection (pane->tree_view), path);
}



/* In the list this selects the file as well */
static void
thunar_column_pane_set_cursor (ThunarStandardView *standard_view,
                               GtkTreePath        *path,
                               gboolean            start_editing)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    xfce_icon_view_set_cursor (pane->icon_view, path, NULL, FALSE);
  else
    gtk_tree_view_set_cursor (pane->tree_view, path, NULL, FALSE);
}



static void
thunar_column_pane_scroll_to_path (ThunarStandardView *standard_view,
                                   GtkTreePath        *path,
                                   gboolean            use_align,
                                   gfloat              row_align,
                                   gfloat              col_align)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  /* the base class can ask for this before the model is set */
  if (pane->icon_view != NULL && xfce_icon_view_get_model (pane->icon_view) != NULL)
    xfce_icon_view_scroll_to_path (pane->icon_view, path, use_align, row_align, col_align);
  else if (pane->tree_view != NULL && gtk_tree_view_get_model (pane->tree_view) != NULL)
    gtk_tree_view_scroll_to_cell (pane->tree_view, path, NULL, use_align, row_align, col_align);
}



static GtkTreePath *
thunar_column_pane_get_path_at_pos (ThunarStandardView *standard_view,
                                    gint                x,
                                    gint                y)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);
  GtkTreePath      *path;

  if (pane->icon_view != NULL)
    return xfce_icon_view_get_path_at_pos (pane->icon_view, x, y);

  if (gtk_tree_view_get_dest_row_at_pos (pane->tree_view, x, y, &path, NULL))
    return path;

  return NULL;
}



static gboolean
thunar_column_pane_get_visible_range (ThunarStandardView *standard_view,
                                      GtkTreePath       **start_path,
                                      GtkTreePath       **end_path)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    return xfce_icon_view_get_visible_range (pane->icon_view, start_path, end_path);
  return gtk_tree_view_get_visible_range (pane->tree_view, start_path, end_path);
}



static void
thunar_column_pane_highlight_path (ThunarStandardView *standard_view,
                                   GtkTreePath        *path)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (standard_view);

  if (pane->icon_view != NULL)
    xfce_icon_view_set_drag_dest_item (pane->icon_view, path, XFCE_ICON_VIEW_DROP_INTO);
  else
    gtk_tree_view_set_drag_dest_row (pane->tree_view, path, GTK_TREE_VIEW_DROP_INTO_OR_AFTER);
}



static void
thunar_column_pane_queue_redraw (ThunarStandardView *standard_view)
{
  gtk_widget_queue_draw (GTK_WIDGET (standard_view));
}



static void
thunar_column_pane_block_selection (ThunarStandardView *standard_view)
{
  g_signal_handlers_block_by_func (thunar_column_pane_get_selection_source (THUNAR_COLUMN_PANE (standard_view)),
                                   thunar_standard_view_selection_changed, standard_view);
}



static void
thunar_column_pane_unblock_selection (ThunarStandardView *standard_view)
{
  g_signal_handlers_unblock_by_func (thunar_column_pane_get_selection_source (THUNAR_COLUMN_PANE (standard_view)),
                                     thunar_standard_view_selection_changed, standard_view);
}



static void
thunar_column_pane_set_message (ThunarColumnPane *pane,
                                const gchar      *message)
{
  if (g_set_str (&pane->message, message))
    {
      atk_object_set_description (gtk_widget_get_accessible (gtk_bin_get_child (GTK_BIN (pane))), message != NULL ? message : "");
      gtk_widget_queue_draw (GTK_WIDGET (pane));
    }
}



static void
thunar_column_pane_load_error (ThunarStandardView *standard_view,
                               const GError       *error)
{
  thunar_column_pane_set_message (THUNAR_COLUMN_PANE (standard_view), error->message);
}



static void
thunar_column_pane_notify_loading (ThunarColumnPane *pane)
{
  if (THUNAR_STANDARD_VIEW (pane)->loading)
    thunar_column_pane_set_message (pane, NULL);
}



static void
thunar_column_pane_zoom_level_changed (ThunarColumnPane *pane)
{
  /* makes the view measure the files again */
  if (pane->icon_view != NULL)
    gtk_cell_layout_set_cell_data_func (GTK_CELL_LAYOUT (pane->icon_view), pane->arrow_renderer, thunar_column_pane_arrow_data_func, NULL, NULL);
  else
    gtk_tree_view_column_queue_resize (gtk_tree_view_get_column (pane->tree_view, 0));
}



static void
thunar_column_pane_arrow_data_func (GtkCellLayout   *layout,
                                    GtkCellRenderer *renderer,
                                    GtkTreeModel    *model,
                                    GtkTreeIter     *iter,
                                    gpointer         data)
{
  g_autoptr (ThunarFile) file = thunar_tree_view_model_get_file (THUNAR_TREE_VIEW_MODEL (model), iter);

  /* an invisible renderer would not do: XfceIconView places the cells of every
   * file with the visibility that the last one left */
  g_object_set (renderer, "icon-name", file != NULL && thunar_file_is_directory (file) ? "fileviewer-folder-symbolic" : NULL, NULL);
}



/* Replaces the selection in one step: emptying it first would show the folder
 * of this column for a moment and add it to the history */
static void
thunar_column_pane_select_only (ThunarColumnPane *pane,
                                GtkTreePath      *path)
{
  thunar_column_pane_block_selection (THUNAR_STANDARD_VIEW (pane));
  thunar_column_pane_unselect_all (THUNAR_STANDARD_VIEW (pane));
  thunar_column_pane_select_path (THUNAR_STANDARD_VIEW (pane), path);
  thunar_column_pane_unblock_selection (THUNAR_STANDARD_VIEW (pane));
  thunar_standard_view_selection_changed (THUNAR_STANDARD_VIEW (pane));
}



/* The file at the coordinates of an event, or FALSE if the event is for no file window */
static gboolean
thunar_column_pane_get_event_path (ThunarColumnPane *pane,
                                   GdkEventButton   *event,
                                   GtkTreePath     **path)
{
  *path = NULL;

  if (pane->icon_view != NULL)
    {
      xfce_icon_view_get_item_at_pos (pane->icon_view, event->x, event->y, path, NULL);
      return TRUE;
    }

  if (event->window != gtk_tree_view_get_bin_window (pane->tree_view))
    return FALSE;
  gtk_tree_view_get_path_at_pos (pane->tree_view, event->x, event->y, path, NULL, NULL, NULL);
  return TRUE;
}



static gboolean
thunar_column_pane_has_several_selected (ThunarColumnPane *pane)
{
  GList   *paths = thunar_column_pane_get_selected_items (THUNAR_STANDARD_VIEW (pane));
  gboolean several = paths != NULL && paths->next != NULL;

  g_list_free_full (paths, (GDestroyNotify) gtk_tree_path_free);
  return several;
}



static gboolean
thunar_column_pane_button_press_event (GtkWidget        *view,
                                       GdkEventButton   *event,
                                       ThunarColumnPane *pane)
{
  ThunarStandardView   *standard_view = THUNAR_STANDARD_VIEW (pane);
  GtkWidget            *window = gtk_widget_get_toplevel (GTK_WIDGET (pane));
  g_autoptr (GtkTreePath) path = NULL;
  gboolean              modified = (event->state & gtk_accelerator_get_default_mod_mask ()) != 0;
  gboolean              handled = FALSE;

  /* the side buttons are for the window: back and forward */
  if (event->button > 3 || !thunar_column_pane_get_event_path (pane, event, &path))
    return FALSE;

  g_signal_emit (pane, pane_signals[PRESSED], 0, event, &handled);
  if (handled)
    return TRUE;

  if (event->type == GDK_BUTTON_PRESS)
    pane->pressed = TRUE;

  thunar_window_focus_view (THUNAR_WINDOW (window), GTK_WIDGET (pane));

  if (path == NULL)
    {
      if (!modified && event->button != 2)
        thunar_column_pane_unselect_all (standard_view);
    }
  /* an unmodified press on a selected row keeps the selection, to drag it */
  else if (event->type == GDK_BUTTON_PRESS
           && (event->button != 1 || !modified)
           && !thunar_column_pane_path_is_selected (pane, path))
    {
      thunar_column_pane_select_only (pane, path);
    }

  /* what was selected can close this column, or select its target when it is a
   * link: nothing is left to do for the view */
  if (gtk_widget_get_parent (GTK_WIDGET (pane)) == NULL
      || (path != NULL && !modified && !thunar_column_pane_path_is_selected (pane, path)))
    return TRUE;

  if (event->type == GDK_BUTTON_PRESS && event->button == 3)
    {
      if (path == NULL)
        thunar_standard_view_context_menu (standard_view);
      else
        thunar_standard_view_queue_popup (standard_view, event);
      gtk_widget_grab_focus (GTK_WIDGET (pane));
      return TRUE;
    }

  if (event->type == GDK_BUTTON_PRESS && event->button == 2)
    {
      if (path != NULL)
        _thunar_standard_view_open_on_middle_click (standard_view, path, event->state);
      return TRUE;
    }

  /* several files are pressed to drag them: the tree view would keep only the
   * pressed one. The release, or the drag that takes its place, ends this. */
  pane->frozen = path != NULL && !modified && thunar_column_pane_has_several_selected (pane);

  return FALSE;
}



/* A click that did not become a drag leaves one of several selected rows */
static gboolean
thunar_column_pane_button_release_event (GtkWidget        *view,
                                         GdkEventButton   *event,
                                         ThunarColumnPane *pane)
{
  g_autoptr (GtkTreePath) path = NULL;

  pane->frozen = FALSE;

  /* the compact list does this by itself */
  if (event->button == 1 && pane->tree_view != NULL
      && (event->state & gtk_accelerator_get_default_mod_mask ()) == 0
      && !gtk_tree_view_is_rubber_banding_active (pane->tree_view)
      && thunar_column_pane_get_event_path (pane, event, &path)
      && path != NULL
      && thunar_column_pane_path_is_selected (pane, path)
      && thunar_column_pane_has_several_selected (pane))
    thunar_column_pane_select_only (pane, path);

  thunar_column_pane_released (pane);
  return FALSE;
}



static void
thunar_column_pane_move_to (ThunarColumnPane *pane,
                            GtkTreePath      *path)
{
  thunar_column_pane_set_cursor (THUNAR_STANDARD_VIEW (pane), path, FALSE);
  if (pane->icon_view != NULL)
    thunar_column_pane_select_only (pane, path);
}



/* Selects the first name that begins with the letters, whatever their case and accents */
static gboolean
thunar_column_pane_select_prefix (ThunarColumnPane *pane,
                                  const gchar      *letters)
{
  GtkTreeModel     *model = GTK_TREE_MODEL (THUNAR_STANDARD_VIEW (pane)->model);
  g_autofree gchar *prefix = thunar_g_utf8_normalize_for_search (letters, TRUE, TRUE);
  gboolean          found = FALSE;
  GtkTreeIter       iter;

  if (!gtk_tree_model_get_iter_first (model, &iter))
    return FALSE;

  do
    {
      g_autofree gchar *name = NULL;
      g_autofree gchar *normalized_name = NULL;

      gtk_tree_model_get (model, &iter, THUNAR_COLUMN_NAME, &name, -1);
      normalized_name = name != NULL ? thunar_g_utf8_normalize_for_search (name, TRUE, TRUE) : NULL;
      if (normalized_name != NULL && g_str_has_prefix (normalized_name, prefix))
        {
          g_autoptr (GtkTreePath) path = gtk_tree_model_get_path (model, &iter);

          thunar_column_pane_move_to (pane, path);
          found = TRUE;
        }
    }
  while (!found && gtk_tree_model_iter_next (model, &iter));

  return found;
}



/* As in the original, the letters show nowhere and take no key from the window,
 * which the search of GtkTreeView does. A letter that fits no name begins another. */
static gboolean
thunar_column_pane_type (ThunarColumnPane *pane,
                         GdkEventKey      *event)
{
  gunichar letter = gdk_keyval_to_unicode (event->keyval);

  if ((event->state & gtk_accelerator_get_default_mod_mask () & ~GDK_SHIFT_MASK) != 0 || !g_unichar_isprint (letter))
    return FALSE;

  if (event->time - pane->typed_time > TYPING_TIME)
    g_string_truncate (pane->typed, 0);
  if (pane->typed->len == 0 && letter == ' ')
    return FALSE;

  pane->typed_time = event->time;
  g_string_append_unichar (pane->typed, letter);
  if (thunar_column_pane_select_prefix (pane, pane->typed->str))
    return TRUE;

  g_string_truncate (pane->typed, 0);
  g_string_append_unichar (pane->typed, letter);
  if (thunar_column_pane_select_prefix (pane, pane->typed->str))
    return TRUE;

  g_string_truncate (pane->typed, 0);
  return FALSE;
}



/* How many files the compact list has from top to bottom */
static gint
thunar_column_pane_get_n_rows (ThunarColumnPane *pane)
{
  gint n_files = gtk_tree_model_iter_n_children (GTK_TREE_MODEL (THUNAR_STANDARD_VIEW (pane)->model), NULL);
  gint n_rows = 1;

  for (; n_rows < n_files; ++n_rows)
    {
      g_autoptr (GtkTreePath) path = gtk_tree_path_new_from_indices (n_rows, -1);
      if (xfce_icon_view_get_item_column (pane->icon_view, path) > 0)
        break;
    }

  return n_rows;
}



/* The arrows go through the compact list as through one column that goes on to
 * the side. FALSE when a key leaves it. */
static gboolean
thunar_column_pane_move_by_key (ThunarColumnPane *pane,
                                guint             keyval)
{
  g_autoptr (GtkTreePath) target = NULL;
  g_autoptr (GtkTreePath) last = NULL;
  g_autoptr (GtkTreePath) cursor = NULL;
  GList                  *selected = thunar_column_pane_get_selected_items (THUNAR_STANDARD_VIEW (pane));
  gint                    n_files = gtk_tree_model_iter_n_children (GTK_TREE_MODEL (THUNAR_STANDARD_VIEW (pane)->model), NULL);
  gboolean                has_selection = selected != NULL;
  gint                    index = 0;

  if (!xfce_icon_view_get_cursor (pane->icon_view, &cursor, NULL) && has_selection)
    cursor = gtk_tree_path_copy (selected->data);
  if (cursor != NULL)
    index = gtk_tree_path_get_indices (cursor)[0];
  g_list_free_full (selected, (GDestroyNotify) gtk_tree_path_free);

  if (n_files == 0)
    return FALSE;

  switch (keyval)
    {
    case GDK_KEY_Up:
    case GDK_KEY_KP_Up:
      index = has_selection ? MAX (index - 1, 0) : index;
      break;

    case GDK_KEY_Down:
    case GDK_KEY_KP_Down:
      index = has_selection ? MIN (index + 1, n_files - 1) : index;
      break;

    case GDK_KEY_Left:
    case GDK_KEY_KP_Left:
      index -= thunar_column_pane_get_n_rows (pane);
      if (!has_selection || index < 0)
        return FALSE;
      break;

    default:
      last = gtk_tree_path_new_from_indices (n_files - 1, -1);
      if (!has_selection || xfce_icon_view_get_item_column (pane->icon_view, cursor) == xfce_icon_view_get_item_column (pane->icon_view, last))
        return FALSE;
      index = MIN (index + thunar_column_pane_get_n_rows (pane), n_files - 1);
      break;
    }

  target = gtk_tree_path_new_from_indices (index, -1);
  thunar_column_pane_move_to (pane, target);
  return TRUE;
}



static gboolean
thunar_column_pane_key_press_event (GtkWidget        *view,
                                    GdkEventKey      *event,
                                    ThunarColumnPane *pane)
{
  if (event->keyval == GDK_KEY_Menu || ((event->state & GDK_SHIFT_MASK) != 0 && event->keyval == GDK_KEY_F10))
    {
      thunar_standard_view_context_menu (THUNAR_STANDARD_VIEW (pane));
      return TRUE;
    }

  if ((event->state & gtk_accelerator_get_default_mod_mask ()) == 0)
    switch (event->keyval)
      {
      case GDK_KEY_Up:
      case GDK_KEY_KP_Up:
      case GDK_KEY_Down:
      case GDK_KEY_KP_Down:
        return pane->icon_view != NULL && thunar_column_pane_move_by_key (pane, event->keyval);

      case GDK_KEY_Left:
      case GDK_KEY_KP_Left:
      case GDK_KEY_Right:
      case GDK_KEY_KP_Right:
        if (pane->icon_view == NULL || !thunar_column_pane_move_by_key (pane, event->keyval))
          g_signal_emit (pane, pane_signals[STEP], 0,
                         event->keyval == GDK_KEY_Left || event->keyval == GDK_KEY_KP_Left ? GTK_DIR_LEFT : GTK_DIR_RIGHT);
        return TRUE;
      }

  return thunar_column_pane_type (pane, event);
}



/* Whether a button is still down on a file, which its view has to stay for */
gboolean
thunar_column_pane_is_pressed (ThunarColumnPane *pane)
{
  return pane->pressed || pane->dropped;
}



/* Shows the files in a list with a file per line, or in a compact one, which
 * goes on to the side. Outside of the handlers of the view, which is replaced.
 * TRUE if it was. */
gboolean
thunar_column_pane_set_compact (ThunarColumnPane *pane,
                                gboolean          compact)
{
  ThunarStandardView     *standard_view = THUNAR_STANDARD_VIEW (pane);
  GtkWidget              *old_view = gtk_bin_get_child (GTK_BIN (pane));
  GtkWidget              *view;
  AtkObject              *old_accessible;
  g_autofree gchar       *name = NULL;
  g_autofree gchar       *description = NULL;
  g_autoptr (GtkTreePath) cursor = NULL;
  gboolean                had_focus = gtk_widget_has_focus (old_view);
  GList                  *selected;

  if (compact == (pane->icon_view != NULL))
    return FALSE;

  old_accessible = gtk_widget_get_accessible (old_view);
  name = g_strdup (atk_object_get_name (old_accessible));
  description = g_strdup (atk_object_get_description (old_accessible));
  selected = thunar_column_pane_get_selected_items (standard_view);
  if (pane->icon_view != NULL)
    xfce_icon_view_get_cursor (pane->icon_view, &cursor, NULL);
  else
    gtk_tree_view_get_cursor (pane->tree_view, &cursor, NULL);

  /* it leaves without a word about its selection */
  g_signal_handlers_disconnect_by_data (thunar_column_pane_get_selection_source (pane), pane);
  g_signal_handlers_disconnect_by_data (old_view, pane);

  view = compact ? thunar_column_pane_create_icon_view (pane) : thunar_column_pane_create_tree_view (pane);
  thunar_standard_view_replace_list_widget (standard_view, view);
  atk_object_set_name (gtk_widget_get_accessible (view), name != NULL ? name : "");
  atk_object_set_description (gtk_widget_get_accessible (view), description != NULL ? description : "");

  if (cursor != NULL)
    thunar_column_pane_set_cursor (standard_view, cursor, FALSE);
  thunar_column_pane_unselect_all (standard_view);
  for (GList *lp = selected; lp != NULL; lp = lp->next)
    thunar_column_pane_select_path (standard_view, lp->data);
  if (selected != NULL)
    thunar_column_pane_scroll_to_path (standard_view, selected->data, FALSE, 0.0f, 0.0f);
  thunar_column_pane_connect_selection (pane);

  if (had_focus)
    gtk_widget_grab_focus (view);

  g_list_free_full (selected, (GDestroyNotify) gtk_tree_path_free);
  return TRUE;
}
