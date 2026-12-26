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
#include "thunar/thunar-private.h"
#include "thunar/thunar-tree-view-model.h"
#include "thunar/thunar-window.h"

#include <gdk/gdkkeysyms.h>



/* Milliseconds in which a letter still belongs to the name being typed */
#define TYPING_TIME (5000)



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
thunar_column_pane_arrow_data_func (GtkTreeViewColumn *column,
                                    GtkCellRenderer   *renderer,
                                    GtkTreeModel      *model,
                                    GtkTreeIter       *iter,
                                    gpointer           data);
static gboolean
thunar_column_pane_button_press_event (GtkTreeView      *tree_view,
                                       GdkEventButton   *event,
                                       ThunarColumnPane *pane);
static gboolean
thunar_column_pane_button_release_event (GtkTreeView      *tree_view,
                                         GdkEventButton   *event,
                                         ThunarColumnPane *pane);
static gboolean
thunar_column_pane_key_press_event (GtkTreeView      *tree_view,
                                    GdkEventKey      *event,
                                    ThunarColumnPane *pane);



struct _ThunarColumnPane
{
  ThunarStandardView __parent__;

  GtkTreeView *tree_view;

  /* GtkTreeView may not change the selection */
  gboolean frozen;

  /* the beginning of the name being typed, and the time of its last letter */
  GString *typed;
  guint32  typed_time;

  /* why the folder could not be listed, shown in place of its files */
  gchar *message;
};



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
thunar_column_pane_init (ThunarColumnPane *pane)
{
  ThunarStandardView *standard_view = THUNAR_STANDARD_VIEW (pane);
  GtkTreeViewColumn  *column;
  GtkCellRenderer    *arrow_renderer;
  GtkTreeSelection   *selection;
  GtkWidget          *tree_view;

  pane->typed = g_string_new (NULL);

  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (pane), GTK_POLICY_NEVER, GTK_POLICY_ALWAYS);
  gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (pane), GTK_SHADOW_NONE);

  tree_view = gtk_tree_view_new ();
  pane->tree_view = GTK_TREE_VIEW (tree_view);
  gtk_tree_view_set_headers_visible (pane->tree_view, FALSE);
  gtk_tree_view_set_show_expanders (pane->tree_view, FALSE);
  gtk_tree_view_set_enable_search (pane->tree_view, FALSE);
  gtk_tree_view_set_rubber_banding (pane->tree_view, TRUE);
  g_signal_connect (tree_view, "button-press-event", G_CALLBACK (thunar_column_pane_button_press_event), pane);
  g_signal_connect (tree_view, "button-release-event", G_CALLBACK (thunar_column_pane_button_release_event), pane);
  g_signal_connect_swapped (tree_view, "drag-begin", G_CALLBACK (thunar_column_pane_thaw), pane);
  g_signal_connect (tree_view, "key-press-event", G_CALLBACK (thunar_column_pane_key_press_event), pane);
  gtk_container_add (GTK_CONTAINER (pane), tree_view);
  gtk_widget_show (tree_view);

  g_object_set (pane, "model-type", THUNAR_TYPE_TREE_VIEW_MODEL, NULL);

  column = gtk_tree_view_column_new ();
  gtk_tree_view_column_set_sizing (column, GTK_TREE_VIEW_COLUMN_FIXED);
  gtk_tree_view_column_set_expand (column, TRUE);

  gtk_tree_view_column_pack_start (column, standard_view->icon_renderer, FALSE);
  gtk_tree_view_column_set_attributes (column, standard_view->icon_renderer, "file", THUNAR_COLUMN_FILE, NULL);

  g_object_set (standard_view->name_renderer, "xalign", 0.0, "ellipsize", PANGO_ELLIPSIZE_MIDDLE, NULL);
  gtk_tree_view_column_pack_start (column, standard_view->name_renderer, TRUE);
  gtk_tree_view_column_set_attributes (column, standard_view->name_renderer, "text", THUNAR_COLUMN_NAME, NULL);

  arrow_renderer = gtk_cell_renderer_pixbuf_new ();
  g_object_set (arrow_renderer, "icon-name", "fileviewer-folder-symbolic", NULL);
  gtk_tree_view_column_pack_end (column, arrow_renderer, FALSE);
  gtk_tree_view_column_set_cell_data_func (column, arrow_renderer, thunar_column_pane_arrow_data_func, NULL, NULL);

  gtk_tree_view_append_column (pane->tree_view, column);
  gtk_tree_view_set_fixed_height_mode (pane->tree_view, TRUE);

  /* the first handler runs before the one of the tree view, which gets the model later */
  g_signal_connect (standard_view->model, "row-deleted", G_CALLBACK (thunar_column_pane_row_deleted), pane);
  g_signal_connect_data (standard_view->model, "row-deleted", G_CALLBACK (thunar_column_pane_thaw), pane, NULL, G_CONNECT_AFTER | G_CONNECT_SWAPPED);

  selection = gtk_tree_view_get_selection (pane->tree_view);
  gtk_tree_selection_set_select_function (selection, thunar_column_pane_can_select, pane, NULL);
  gtk_tree_selection_set_mode (selection, GTK_SELECTION_MULTIPLE);
  g_signal_connect_swapped (selection, "changed", G_CALLBACK (thunar_standard_view_selection_changed), pane);

  g_signal_connect (pane, "notify::zoom-level", G_CALLBACK (thunar_column_pane_zoom_level_changed), NULL);
  g_signal_connect (pane, "notify::loading", G_CALLBACK (thunar_column_pane_notify_loading), NULL);

  gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (pane)), "column-pane");
}



static void
thunar_column_pane_constructed (GObject *object)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (object);

  g_signal_connect_object (THUNAR_STANDARD_VIEW (pane)->model, "row-changed",
                           G_CALLBACK (gtk_widget_queue_draw), pane->tree_view, G_CONNECT_SWAPPED);

  (*G_OBJECT_CLASS (thunar_column_pane_parent_class)->constructed) (object);
}



static void
thunar_column_pane_finalize (GObject *object)
{
  g_free (THUNAR_COLUMN_PANE (object)->message);
  g_string_free (THUNAR_COLUMN_PANE (object)->typed, TRUE);

  (*G_OBJECT_CLASS (thunar_column_pane_parent_class)->finalize) (object);
}



static gboolean
thunar_column_pane_draw (GtkWidget *widget,
                         cairo_t   *cr)
{
  ThunarColumnPane *pane = THUNAR_COLUMN_PANE (widget);
  GtkWidget        *tree_view = GTK_WIDGET (pane->tree_view);
  PangoLayout      *layout;
  gint              x, y;

  (*GTK_WIDGET_CLASS (thunar_column_pane_parent_class)->draw) (widget, cr);

  if (pane->message != NULL)
    {
      gtk_widget_translate_coordinates (tree_view, widget, 0, 0, &x, &y);
      layout = gtk_widget_create_pango_layout (tree_view, pane->message);
      pango_layout_set_width (layout, MAX (gtk_widget_get_allocated_width (tree_view) - 16, 1) * PANGO_SCALE);
      pango_layout_set_wrap (layout, PANGO_WRAP_WORD_CHAR);
      gtk_render_layout (gtk_widget_get_style_context (tree_view), cr, x + 8, y + 8, layout);
      g_object_unref (layout);
    }

  return FALSE;
}



static GList *
thunar_column_pane_get_selected_items (ThunarStandardView *standard_view)
{
  return gtk_tree_selection_get_selected_rows (gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view), NULL);
}



static void
thunar_column_pane_select_all (ThunarStandardView *standard_view)
{
  gtk_tree_selection_select_all (gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view));
}



static void
thunar_column_pane_unselect_all (ThunarStandardView *standard_view)
{
  gtk_tree_selection_unselect_all (gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view));
}



static void
thunar_column_pane_selection_invert (ThunarStandardView *standard_view)
{
  GtkTreeSelection *selection = gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view);
  GList            *paths = gtk_tree_selection_get_selected_rows (selection, NULL);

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
  gtk_tree_selection_select_path (gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view), path);
}



static void
thunar_column_pane_set_cursor (ThunarStandardView *standard_view,
                               GtkTreePath        *path,
                               gboolean            start_editing)
{
  gtk_tree_view_set_cursor (THUNAR_COLUMN_PANE (standard_view)->tree_view, path, NULL, FALSE);
}



static void
thunar_column_pane_scroll_to_path (ThunarStandardView *standard_view,
                                   GtkTreePath        *path,
                                   gboolean            use_align,
                                   gfloat              row_align,
                                   gfloat              col_align)
{
  GtkTreeView *tree_view = THUNAR_COLUMN_PANE (standard_view)->tree_view;

  /* the base class can ask for this before the model is set */
  if (gtk_tree_view_get_model (tree_view) != NULL)
    gtk_tree_view_scroll_to_cell (tree_view, path, NULL, use_align, row_align, col_align);
}



static GtkTreePath *
thunar_column_pane_get_path_at_pos (ThunarStandardView *standard_view,
                                    gint                x,
                                    gint                y)
{
  GtkTreePath *path;

  if (gtk_tree_view_get_dest_row_at_pos (THUNAR_COLUMN_PANE (standard_view)->tree_view, x, y, &path, NULL))
    return path;

  return NULL;
}



static gboolean
thunar_column_pane_get_visible_range (ThunarStandardView *standard_view,
                                      GtkTreePath       **start_path,
                                      GtkTreePath       **end_path)
{
  return gtk_tree_view_get_visible_range (THUNAR_COLUMN_PANE (standard_view)->tree_view, start_path, end_path);
}



static void
thunar_column_pane_highlight_path (ThunarStandardView *standard_view,
                                   GtkTreePath        *path)
{
  gtk_tree_view_set_drag_dest_row (THUNAR_COLUMN_PANE (standard_view)->tree_view, path, GTK_TREE_VIEW_DROP_INTO_OR_AFTER);
}



static void
thunar_column_pane_queue_redraw (ThunarStandardView *standard_view)
{
  gtk_widget_queue_draw (GTK_WIDGET (THUNAR_COLUMN_PANE (standard_view)->tree_view));
}



static void
thunar_column_pane_block_selection (ThunarStandardView *standard_view)
{
  g_signal_handlers_block_by_func (gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view),
                                   thunar_standard_view_selection_changed, standard_view);
}



static void
thunar_column_pane_unblock_selection (ThunarStandardView *standard_view)
{
  g_signal_handlers_unblock_by_func (gtk_tree_view_get_selection (THUNAR_COLUMN_PANE (standard_view)->tree_view),
                                     thunar_standard_view_selection_changed, standard_view);
}



static void
thunar_column_pane_set_message (ThunarColumnPane *pane,
                                const gchar      *message)
{
  AtkObject *accessible = gtk_widget_get_accessible (GTK_WIDGET (pane->tree_view));

  if (g_set_str (&pane->message, message))
    {
      atk_object_set_description (accessible, message != NULL ? message : "");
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
  /* makes the tree view measure the fixed row height again */
  if (gtk_tree_view_get_column (pane->tree_view, 0) != NULL)
    gtk_tree_view_column_queue_resize (gtk_tree_view_get_column (pane->tree_view, 0));
}



static void
thunar_column_pane_arrow_data_func (GtkTreeViewColumn *column,
                                    GtkCellRenderer   *renderer,
                                    GtkTreeModel      *model,
                                    GtkTreeIter       *iter,
                                    gpointer           data)
{
  g_autoptr (ThunarFile) file = thunar_tree_view_model_get_file (THUNAR_TREE_VIEW_MODEL (model), iter);

  g_object_set (renderer, "visible", file != NULL && thunar_file_is_directory (file), NULL);
}



/* Replaces the selection in one step: emptying it first would show the folder
 * of this column for a moment and add it to the history */
static void
thunar_column_pane_select_only (ThunarColumnPane *pane,
                                GtkTreePath      *path)
{
  GtkTreeSelection *selection = gtk_tree_view_get_selection (pane->tree_view);

  thunar_column_pane_block_selection (THUNAR_STANDARD_VIEW (pane));
  gtk_tree_selection_unselect_all (selection);
  gtk_tree_selection_select_path (selection, path);
  thunar_column_pane_unblock_selection (THUNAR_STANDARD_VIEW (pane));
  thunar_standard_view_selection_changed (THUNAR_STANDARD_VIEW (pane));
}



static gboolean
thunar_column_pane_button_press_event (GtkTreeView      *tree_view,
                                       GdkEventButton   *event,
                                       ThunarColumnPane *pane)
{
  ThunarStandardView *standard_view = THUNAR_STANDARD_VIEW (pane);
  GtkTreeSelection   *selection = gtk_tree_view_get_selection (tree_view);
  GtkWidget          *window = gtk_widget_get_toplevel (GTK_WIDGET (pane));
  GtkTreePath        *path = NULL;
  gboolean            modified = (event->state & gtk_accelerator_get_default_mod_mask ()) != 0;

  /* the side buttons are for the window: back and forward */
  if (event->window != gtk_tree_view_get_bin_window (tree_view) || event->button > 3)
    return FALSE;

  thunar_window_focus_view (THUNAR_WINDOW (window), GTK_WIDGET (pane));

  if (!gtk_tree_view_get_path_at_pos (tree_view, event->x, event->y, &path, NULL, NULL, NULL))
    {
      if (!modified && event->button != 2)
        gtk_tree_selection_unselect_all (selection);
    }
  /* an unmodified press on a selected row keeps the selection, to drag it */
  else if (event->type == GDK_BUTTON_PRESS
           && (event->button != 1 || !modified)
           && !gtk_tree_selection_path_is_selected (selection, path))
    {
      thunar_column_pane_select_only (pane, path);
    }

  /* what was selected can close this column, or select its target when it is a
   * link: nothing is left to do for the tree view */
  if (gtk_widget_get_parent (GTK_WIDGET (pane)) == NULL
      || (path != NULL && !modified && !gtk_tree_selection_path_is_selected (selection, path)))
    {
      gtk_tree_path_free (path);
      return TRUE;
    }

  if (event->type == GDK_BUTTON_PRESS && event->button == 3)
    {
      if (path == NULL)
        thunar_standard_view_context_menu (standard_view);
      else
        thunar_standard_view_queue_popup (standard_view, event);
      gtk_widget_grab_focus (GTK_WIDGET (tree_view));
      gtk_tree_path_free (path);
      return TRUE;
    }

  if (event->type == GDK_BUTTON_PRESS && event->button == 2)
    {
      if (path != NULL)
        _thunar_standard_view_open_on_middle_click (standard_view, path, event->state);
      gtk_tree_path_free (path);
      return TRUE;
    }

  /* several files are pressed to drag them: the tree view would keep only the
   * pressed one. The release, or the drag that takes its place, ends this. */
  pane->frozen = path != NULL && !modified && gtk_tree_selection_count_selected_rows (selection) > 1;

  gtk_tree_path_free (path);
  return FALSE;
}



/* A click that did not become a drag leaves one of several selected rows */
static gboolean
thunar_column_pane_button_release_event (GtkTreeView      *tree_view,
                                         GdkEventButton   *event,
                                         ThunarColumnPane *pane)
{
  GtkTreeSelection *selection = gtk_tree_view_get_selection (tree_view);
  GtkTreePath      *path = NULL;

  pane->frozen = FALSE;

  if (event->button == 1 && event->window == gtk_tree_view_get_bin_window (tree_view)
      && (event->state & gtk_accelerator_get_default_mod_mask ()) == 0
      && !gtk_tree_view_is_rubber_banding_active (tree_view)
      && gtk_tree_selection_count_selected_rows (selection) > 1
      && gtk_tree_view_get_path_at_pos (tree_view, event->x, event->y, &path, NULL, NULL, NULL)
      && gtk_tree_selection_path_is_selected (selection, path))
    thunar_column_pane_select_only (pane, path);

  gtk_tree_path_free (path);
  return FALSE;
}



/* Selects the first name that begins with the letters, whatever their case and accents */
static gboolean
thunar_column_pane_select_prefix (ThunarColumnPane *pane,
                                  const gchar      *letters)
{
  GtkTreeModel     *model = gtk_tree_view_get_model (pane->tree_view);
  g_autofree gchar *prefix = thunar_g_utf8_normalize_for_search (letters, TRUE, TRUE);
  gboolean          found = FALSE;
  GtkTreeIter       iter;

  if (model == NULL || !gtk_tree_model_get_iter_first (model, &iter))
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

          gtk_tree_view_set_cursor (pane->tree_view, path, NULL, FALSE);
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



static gboolean
thunar_column_pane_key_press_event (GtkTreeView      *tree_view,
                                    GdkEventKey      *event,
                                    ThunarColumnPane *pane)
{
  if (event->keyval == GDK_KEY_Menu || ((event->state & GDK_SHIFT_MASK) != 0 && event->keyval == GDK_KEY_F10))
    {
      thunar_standard_view_context_menu (THUNAR_STANDARD_VIEW (pane));
      return TRUE;
    }

  return thunar_column_pane_type (pane, event);
}



GtkTreeView *
thunar_column_pane_get_tree_view (ThunarColumnPane *pane)
{
  return pane->tree_view;
}
