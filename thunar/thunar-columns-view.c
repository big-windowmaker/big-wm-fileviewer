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

#include "thunar/thunar-columns-view.h"

#include "thunar/thunar-action-manager.h"
#include "thunar/thunar-column-pane.h"
#include "thunar/thunar-column-strip.h"
#include "thunar/thunar-gio-extensions.h"
#include "thunar/thunar-private.h"
#include "thunar/thunar-util.h"
#include "thunar/thunar-window.h"



static void
thunar_columns_view_component_init (ThunarComponentIface *iface);
static void
thunar_columns_view_view_init (ThunarViewIface *iface);
static void
thunar_columns_view_constructed (GObject *object);
static void
thunar_columns_view_dispose (GObject *object);
static void
thunar_columns_view_finalize (GObject *object);
static void
thunar_columns_view_grab_focus (GtkWidget *widget);
static AtkObject *
thunar_columns_view_get_accessible (GtkWidget *widget);
static void
thunar_columns_view_set_focus_child (ThunarColumnsView *columns_view,
                                     GtkWidget         *child);
static void
thunar_columns_view_show_directory (ThunarStandardView *standard_view,
                                    ThunarFile         *directory);
static ThunarStandardView *
thunar_columns_view_get_selection_view (ThunarStandardView *standard_view);
static ThunarStandardView *
thunar_columns_view_activate_contents (ThunarStandardView *standard_view);
static GList *
thunar_columns_view_get_selected_items (ThunarStandardView *standard_view);
static void
thunar_columns_view_select_all (ThunarStandardView *standard_view);
static void
thunar_columns_view_unselect_all (ThunarStandardView *standard_view);
static void
thunar_columns_view_selection_invert (ThunarStandardView *standard_view);
static void
thunar_columns_view_queue_redraw (ThunarStandardView *standard_view);
static void
thunar_columns_view_set_selected_files_component (ThunarComponent *component,
                                                  GList           *selected_files);
static void
thunar_columns_view_set_selected_files (ThunarView *view,
                                        GList      *selected_files);
static void
thunar_columns_view_set_show_hidden (ThunarView *view,
                                     gboolean    show_hidden);
static void
thunar_columns_view_set_zoom_level (ThunarView     *view,
                                    ThunarZoomLevel zoom_level);
static void
thunar_columns_view_reload (ThunarView *view,
                            gboolean    reload_info);
static gboolean
thunar_columns_view_get_visible_range (ThunarView  *view,
                                       ThunarFile **start_file,
                                       ThunarFile **end_file);
static void
thunar_columns_view_scroll_to_file (ThunarView *view,
                                    ThunarFile *file,
                                    gboolean    select_file,
                                    gboolean    use_align,
                                    gfloat      row_align,
                                    gfloat      col_align);
static void
thunar_columns_view_root_changed (ThunarColumnsView *columns_view);
static void
thunar_columns_view_sort_changed (ThunarColumnsView *columns_view,
                                  GtkTreeSortable   *source);
static void
thunar_columns_view_placement_changed (ThunarColumnsView *columns_view,
                                       GParamSpec        *pspec,
                                       GObject           *model);
static void
thunar_columns_view_pane_zoom_changed (ThunarColumnsView *columns_view,
                                       GParamSpec        *pspec,
                                       ThunarView        *pane);



typedef struct
{
  ThunarStandardView *view;

  /* the selection last seen, to tell a change from a repeated signal */
  GList *selection;
} ThunarColumnEntry;

struct _ThunarColumnsView
{
  ThunarStandardView __parent__;

  ThunarColumnStrip *strip;

  /* one ThunarColumnEntry for each folder from the root to the current directory */
  GPtrArray *columns;

  /* the column whose selection is the selection of this view */
  guint active;

  /* set while the columns are made to match the current directory */
  gboolean updating;

  GBinding *contents_loading;

  /* a column entered by keyboard before its files were known */
  ThunarStandardView *entered;

  /* gives the columns their widths and lists */
  guint arrange_id;

  /* the last click, whose second half can fall on what took its place */
  guint32  click_time;
  gdouble  click_x;
  gdouble  click_y;
  gboolean moved_since_click;
};

static ThunarViewIface *parent_view_iface;



G_DEFINE_FINAL_TYPE_WITH_CODE (ThunarColumnsView, thunar_columns_view, THUNAR_TYPE_STANDARD_VIEW,
                               G_IMPLEMENT_INTERFACE (THUNAR_TYPE_COMPONENT, thunar_columns_view_component_init)
                               G_IMPLEMENT_INTERFACE (THUNAR_TYPE_VIEW, thunar_columns_view_view_init))



static void
thunar_columns_view_class_init (ThunarColumnsViewClass *klass)
{
  ThunarStandardViewClass *thunarstandard_view_class = THUNAR_STANDARD_VIEW_CLASS (klass);
  GtkWidgetClass          *gtkwidget_class = GTK_WIDGET_CLASS (klass);
  GObjectClass            *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->constructed = thunar_columns_view_constructed;
  gobject_class->dispose = thunar_columns_view_dispose;
  gobject_class->finalize = thunar_columns_view_finalize;

  gtkwidget_class->grab_focus = thunar_columns_view_grab_focus;
  gtkwidget_class->get_accessible = thunar_columns_view_get_accessible;

  thunarstandard_view_class->show_directory = thunar_columns_view_show_directory;
  thunarstandard_view_class->get_selection_view = thunar_columns_view_get_selection_view;
  thunarstandard_view_class->activate_contents = thunar_columns_view_activate_contents;
  thunarstandard_view_class->get_selected_items = thunar_columns_view_get_selected_items;
  thunarstandard_view_class->select_all = thunar_columns_view_select_all;
  thunarstandard_view_class->unselect_all = thunar_columns_view_unselect_all;
  thunarstandard_view_class->selection_invert = thunar_columns_view_selection_invert;
  thunarstandard_view_class->queue_redraw = thunar_columns_view_queue_redraw;
  thunarstandard_view_class->zoom_level_property_name = "last-columns-view-zoom-level";
}



static void
thunar_columns_view_component_init (ThunarComponentIface *iface)
{
  iface->set_selected_files = thunar_columns_view_set_selected_files_component;
}



static void
thunar_columns_view_view_init (ThunarViewIface *iface)
{
  parent_view_iface = g_type_interface_peek_parent (iface);

  iface->set_selected_files = thunar_columns_view_set_selected_files;
  iface->set_show_hidden = thunar_columns_view_set_show_hidden;
  iface->set_zoom_level = thunar_columns_view_set_zoom_level;
  iface->reload = thunar_columns_view_reload;
  iface->get_visible_range = thunar_columns_view_get_visible_range;
  iface->scroll_to_file = thunar_columns_view_scroll_to_file;
}



static void
thunar_columns_view_column_free (gpointer data)
{
  ThunarColumnEntry *column = data;

  thunar_g_list_free_full (column->selection);
  g_free (column);
}



static ThunarColumnEntry *
thunar_columns_view_get_column (ThunarColumnsView *columns_view,
                                guint              nth)
{
  return g_ptr_array_index (columns_view->columns, nth);
}



static ThunarStandardView *
thunar_columns_view_get_pane (ThunarColumnsView *columns_view,
                              guint              nth)
{
  return thunar_columns_view_get_column (columns_view, nth)->view;
}



static ThunarFile *
thunar_columns_view_get_folder (ThunarColumnsView *columns_view,
                                guint              nth)
{
  return thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (thunar_columns_view_get_pane (columns_view, nth)));
}



/* The last column shows a compact list in all the width that is left. No drag
 * or button press loses the view which it began on. */
static gboolean
thunar_columns_view_arrange (gpointer user_data)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (user_data);
  guint              last = columns_view->columns->len - 1;

  columns_view->arrange_id = 0;

  for (guint n = 0; n <= last; ++n)
    if (thunar_column_pane_is_pressed (THUNAR_COLUMN_PANE (thunar_columns_view_get_pane (columns_view, n)))
        || thunar_standard_view_is_drag_source (thunar_columns_view_get_pane (columns_view, n)))
      return G_SOURCE_REMOVE;

  columns_view->updating = TRUE;
  for (guint n = 0; n <= last; ++n)
    {
      ThunarStandardView *pane = thunar_columns_view_get_pane (columns_view, n);

      columns_view->moved_since_click |= thunar_column_pane_set_compact (THUNAR_COLUMN_PANE (pane), n == last);
      thunar_column_strip_set_span (columns_view->strip, GTK_WIDGET (pane), n == last ? 0 : 1);
    }
  columns_view->updating = FALSE;

  thunar_column_strip_show_child (columns_view->strip, last);
  return G_SOURCE_REMOVE;
}



/* Waits for the handlers of the views to return, and comes before the next frame */
static void
thunar_columns_view_queue_arrange (ThunarColumnsView *columns_view)
{
  if (columns_view->arrange_id == 0 && columns_view->columns->len > 0)
    columns_view->arrange_id = g_idle_add_full (G_PRIORITY_HIGH_IDLE, thunar_columns_view_arrange, columns_view, NULL);
}



static void
thunar_columns_view_unselect_pane (ThunarColumnsView *columns_view,
                                   guint              nth)
{
  ThunarStandardView *pane = thunar_columns_view_get_pane (columns_view, nth);

  (*THUNAR_STANDARD_VIEW_GET_CLASS (pane)->unselect_all) (pane);
}



/* Index of the column that is @widget */
static gboolean
thunar_columns_view_find_pane (ThunarColumnsView *columns_view,
                               gpointer           widget,
                               guint             *nth)
{
  for (*nth = 0; *nth < columns_view->columns->len; ++*nth)
    if ((gpointer) thunar_columns_view_get_pane (columns_view, *nth) == widget)
      return TRUE;

  return FALSE;
}



/* The folder which is the whole selection of a column, or NULL */
static ThunarFile *
thunar_columns_view_get_selected_folder (ThunarColumnsView *columns_view,
                                         guint              nth)
{
  GList *selection = thunar_columns_view_get_column (columns_view, nth)->selection;

  if (selection == NULL || selection->next != NULL || !thunar_file_is_directory (selection->data))
    return NULL;
  return selection->data;
}



/* The column whose contents the user means: the last one while the selection
 * is just the folder that it lists */
static guint
thunar_columns_view_get_contents (ThunarColumnsView *columns_view)
{
  guint last = columns_view->columns->len - 1;

  if (columns_view->active < last
      && thunar_columns_view_get_selected_folder (columns_view, columns_view->active) == thunar_columns_view_get_folder (columns_view, last))
    return last;
  return columns_view->active;
}



static void
thunar_columns_view_init (ThunarColumnsView *columns_view)
{
  GtkWidget *strip;

  columns_view->columns = g_ptr_array_new_with_free_func (thunar_columns_view_column_free);

  /* the icon path above has the scroller */
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (columns_view), GTK_POLICY_EXTERNAL, GTK_POLICY_NEVER);

  strip = thunar_column_strip_new ();
  columns_view->strip = THUNAR_COLUMN_STRIP (strip);
  thunar_column_strip_set_resizable (columns_view->strip, TRUE);
  g_object_bind_property (THUNAR_STANDARD_VIEW (columns_view)->preferences, "last-columns-view-column-width",
                          strip, "desired-width", G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  g_signal_connect_swapped (strip, "set-focus-child", G_CALLBACK (thunar_columns_view_set_focus_child), columns_view);
  gtk_container_add (GTK_CONTAINER (columns_view), strip);
  gtk_widget_show (strip);

  g_signal_connect (columns_view, "notify::root", G_CALLBACK (thunar_columns_view_root_changed), NULL);

  /* this model stays empty: it holds the sort and hidden files settings */
  g_object_set (columns_view, "model-type", THUNAR_TYPE_TREE_VIEW_MODEL, NULL);
}



static void
thunar_columns_view_constructed (GObject *object)
{
  (*G_OBJECT_CLASS (thunar_columns_view_parent_class)->constructed) (object);

  g_signal_connect_object (THUNAR_STANDARD_VIEW (object)->model, "sort-column-changed",
                           G_CALLBACK (thunar_columns_view_sort_changed), object, G_CONNECT_SWAPPED);
  g_signal_connect_object (THUNAR_STANDARD_VIEW (object)->model, "notify::folders-first",
                           G_CALLBACK (thunar_columns_view_placement_changed), object, G_CONNECT_SWAPPED);
  g_signal_connect_object (THUNAR_STANDARD_VIEW (object)->model, "notify::hidden-last",
                           G_CALLBACK (thunar_columns_view_placement_changed), object, G_CONNECT_SWAPPED);
}



static void
thunar_columns_view_destroy_pane (gpointer pane)
{
  gtk_widget_destroy (pane);
  g_object_unref (pane);
}



static void
thunar_columns_view_destroy_pane_later (GtkWidget *pane)
{
  /* a drag can release its column more than once */
  g_signal_handlers_disconnect_by_func (pane, thunar_columns_view_destroy_pane_later, NULL);
  g_idle_add_once (thunar_columns_view_destroy_pane, pane);
}



/* Removes the columns from @first on. A click can close its own column, whose
 * handlers are still to return, and a drag gets its files from its column until
 * it ends: each lives until then. */
static void
thunar_columns_view_truncate (ThunarColumnsView *columns_view,
                              guint              first)
{
  while (columns_view->columns->len > first)
    {
      ThunarStandardView *pane = thunar_columns_view_get_pane (columns_view, columns_view->columns->len - 1);

      g_signal_handlers_disconnect_by_data (pane, columns_view);
      g_signal_handlers_disconnect_by_data (pane->model, columns_view);
      g_ptr_array_remove_index (columns_view->columns, columns_view->columns->len - 1);
      if (columns_view->entered == pane)
        columns_view->entered = NULL;

      /* stops the load, and a removed folder has nothing more to tell */
      thunar_navigator_set_current_directory (THUNAR_NAVIGATOR (pane), NULL, FALSE);

      g_object_ref (pane);
      gtk_container_remove (GTK_CONTAINER (columns_view->strip), GTK_WIDGET (pane));
      if (thunar_standard_view_is_drag_source (pane))
        g_signal_connect (pane, "released", G_CALLBACK (thunar_columns_view_destroy_pane_later), NULL);
      else
        thunar_columns_view_destroy_pane_later (GTK_WIDGET (pane));
    }
}



static void
thunar_columns_view_dispose (GObject *object)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (object);

  columns_view->updating = TRUE;
  g_clear_handle_id (&columns_view->arrange_id, g_source_remove);
  g_clear_pointer (&columns_view->contents_loading, g_binding_unbind);
  thunar_columns_view_truncate (columns_view, 0);

  (*G_OBJECT_CLASS (thunar_columns_view_parent_class)->dispose) (object);
}



static void
thunar_columns_view_finalize (GObject *object)
{
  g_ptr_array_unref (THUNAR_COLUMNS_VIEW (object)->columns);

  (*G_OBJECT_CLASS (thunar_columns_view_parent_class)->finalize) (object);
}



static void
thunar_columns_view_grab_focus (GtkWidget *widget)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (widget);

  if (columns_view->columns->len > 0)
    gtk_widget_grab_focus (GTK_WIDGET (thunar_columns_view_get_pane (columns_view, columns_view->active)));
}



static AtkObject *
thunar_columns_view_get_accessible (GtkWidget *widget)
{
  AtkObject *object = (*GTK_WIDGET_CLASS (thunar_columns_view_parent_class)->get_accessible) (widget);

  atk_object_set_description (object, _("One column for each folder of the path"));
  atk_object_set_name (object, _("Columns view"));
  atk_object_set_role (object, ATK_ROLE_DIRECTORY_PANE);

  return object;
}



/* Shows the text of the column which has the selection, or of the folder
 * listed last while the selection is just that folder */
static void
thunar_columns_view_update_statusbar (ThunarColumnsView *columns_view)
{
  g_autofree gchar *text = NULL;

  g_object_get (thunar_columns_view_get_pane (columns_view, thunar_columns_view_get_contents (columns_view)), "statusbar-text", &text, NULL);
  thunar_standard_view_set_statusbar_text (THUNAR_STANDARD_VIEW (columns_view), text);
  g_object_notify (G_OBJECT (columns_view), "statusbar-text");
}



static void
thunar_columns_view_pane_statusbar_changed (ThunarColumnsView *columns_view,
                                            GParamSpec        *pspec,
                                            GtkWidget         *pane)
{
  if (!columns_view->updating
      && pane == GTK_WIDGET (thunar_columns_view_get_pane (columns_view, thunar_columns_view_get_contents (columns_view))))
    thunar_columns_view_update_statusbar (columns_view);
}



/* A folder opened below a drag shows its files after the ones the pointer is
 * at, which stay where they are */
static void
thunar_columns_view_hold (ThunarColumnsView *columns_view)
{
  GdkDevice *pointer = gdk_seat_get_pointer (gdk_display_get_default_seat (gtk_widget_get_display (GTK_WIDGET (columns_view))));
  guint      last = columns_view->columns->len - 1;

  thunar_column_strip_hold (columns_view->strip);
  for (guint n = 0; n < last; ++n)
    {
      GtkWidget *pane = GTK_WIDGET (thunar_columns_view_get_pane (columns_view, n));

      if (thunar_column_strip_get_span (columns_view->strip, pane) == 0)
        thunar_column_strip_set_span (columns_view->strip, pane, thunar_column_strip_get_span_at_pointer (columns_view->strip, pane, pointer));
    }
  thunar_column_strip_set_span (columns_view->strip, GTK_WIDGET (thunar_columns_view_get_pane (columns_view, last)), 0);
}



/* Tells the window about the selection after the columns or the active one changed */
static void
thunar_columns_view_selection_updated (ThunarColumnsView *columns_view)
{
  if (thunar_window_is_opening_for_drag (gtk_widget_get_toplevel (GTK_WIDGET (columns_view))))
    thunar_columns_view_hold (columns_view);
  else
    thunar_columns_view_queue_arrange (columns_view);

  g_object_notify (G_OBJECT (columns_view), "selected-files");
  thunar_columns_view_update_statusbar (columns_view);
}



/* Makes the selection of a column the selection of the view, and shows what it selects */
static void
thunar_columns_view_activate (ThunarColumnsView *columns_view,
                              guint              nth)
{
  ThunarFile *directory = thunar_columns_view_get_selected_folder (columns_view, nth);
  ThunarFile *current_directory = thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (columns_view));
  guint       last = columns_view->columns->len - 1;

  columns_view->active = nth;

  /* only one column has the selection, besides the folders of the path */
  if (nth < last && thunar_columns_view_get_column (columns_view, last)->selection != NULL)
    {
      columns_view->updating = TRUE;
      thunar_columns_view_unselect_pane (columns_view, last);
      columns_view->updating = FALSE;
    }

  thunar_columns_view_selection_updated (columns_view);

  if (directory == NULL)
    directory = thunar_columns_view_get_folder (columns_view, nth);
  if (directory == current_directory)
    return;

  /* a folder with a view of its own replaces this one, and a link can close its column */
  g_object_ref (columns_view);
  g_object_ref (directory);
  thunar_navigator_change_directory (THUNAR_NAVIGATOR (columns_view), directory, FALSE);

  /* the target of a link may be the folder which is listed already */
  if (thunar_file_is_symlink (directory)
      && thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (columns_view)) == current_directory)
    thunar_columns_view_show_directory (THUNAR_STANDARD_VIEW (columns_view), current_directory);
  g_object_unref (directory);
  g_object_unref (columns_view);
}



static void
thunar_columns_view_pane_selection_changed (ThunarColumnsView *columns_view,
                                            GParamSpec        *pspec,
                                            GtkWidget         *pane)
{
  ThunarColumnEntry *column;
  GList             *selection, *lp, *lq;
  guint              nth;

  if (!thunar_columns_view_find_pane (columns_view, pane, &nth))
    return;

  column = thunar_columns_view_get_column (columns_view, nth);
  selection = thunar_component_get_selected_files (THUNAR_COMPONENT (pane));
  for (lp = selection, lq = column->selection; lp != NULL && lq != NULL && lp->data == lq->data; lp = lp->next, lq = lq->next)
    ;
  if (lp == NULL && lq == NULL)
    return;

  thunar_g_list_free_full (column->selection);
  column->selection = thunar_g_list_copy_deep (selection);

  if (columns_view->updating)
    return;

  /* a folder of the path which finished loading selects the next one */
  if (nth + 1 < columns_view->columns->len && nth != columns_view->active
      && thunar_columns_view_get_selected_folder (columns_view, nth) == thunar_columns_view_get_folder (columns_view, nth + 1))
    return;

  thunar_columns_view_activate (columns_view, nth);
}



static void
thunar_columns_view_set_focus_child (ThunarColumnsView *columns_view,
                                     GtkWidget         *child)
{
  guint nth;

  if (child != NULL && !columns_view->updating
      && thunar_columns_view_find_pane (columns_view, child, &nth) && nth != columns_view->active)
    thunar_columns_view_activate (columns_view, nth);
}



/* Moves the focus to the column of the selected folder */
static gboolean
thunar_columns_view_enter_folder (ThunarColumnsView *columns_view,
                                  guint              nth)
{
  if (nth + 1 >= columns_view->columns->len || thunar_columns_view_get_selected_folder (columns_view, nth) == NULL)
    return FALSE;

  gtk_widget_grab_focus (GTK_WIDGET (thunar_columns_view_get_pane (columns_view, nth + 1)));
  return TRUE;
}



static void
thunar_columns_view_select_entered (ThunarColumnsView  *columns_view,
                                    GParamSpec         *pspec,
                                    ThunarStandardView *pane)
{
  if (pane != columns_view->entered || pane->loading)
    return;

  columns_view->entered = NULL;
  if (gtk_container_get_focus_child (GTK_CONTAINER (columns_view->strip)) == GTK_WIDGET (pane))
    thunar_standard_view_select_first_file (pane);
}



/* Goes to the folder of @pane, or into the one selected there */
static void
thunar_columns_view_step (ThunarColumnsView *columns_view,
                          GtkDirectionType   direction,
                          GtkWidget         *pane)
{
  gboolean rtl = gtk_widget_get_direction (GTK_WIDGET (columns_view)) == GTK_TEXT_DIR_RTL;
  guint    nth;

  if (!thunar_columns_view_find_pane (columns_view, pane, &nth))
    return;

  if ((direction == GTK_DIR_LEFT) != rtl)
    {
      if (nth > 0)
        gtk_widget_grab_focus (GTK_WIDGET (thunar_columns_view_get_pane (columns_view, nth - 1)));
    }
  else if (thunar_columns_view_enter_folder (columns_view, nth))
    {
      columns_view->entered = thunar_columns_view_get_pane (columns_view, nth + 1);
      thunar_columns_view_select_entered (columns_view, NULL, columns_view->entered);
    }
  else if (thunar_columns_view_get_column (columns_view, nth)->selection == NULL)
    {
      thunar_standard_view_select_first_file (THUNAR_STANDARD_VIEW (pane));
    }
}



static void
thunar_columns_view_activate_selection (ThunarColumnsView *columns_view,
                                        GtkWidget         *pane)
{
  GtkWidget *window = gtk_widget_get_toplevel (GTK_WIDGET (columns_view));
  guint      nth;

  if (thunar_columns_view_find_pane (columns_view, pane, &nth) && !thunar_columns_view_enter_folder (columns_view, nth))
    thunar_action_manager_activate_selected_files (thunar_window_get_action_manager (THUNAR_WINDOW (window)),
                                                   THUNAR_ACTION_MANAGER_CHANGE_DIRECTORY, NULL, TRUE);
}



/* The first click of a double click can move the columns: the second one is
 * for the same file, whatever is at its place by then */
static gboolean
thunar_columns_view_pane_pressed (ThunarColumnsView *columns_view,
                                  GdkEventButton    *event,
                                  GtkWidget         *pane)
{
  GtkSettings *settings = gtk_widget_get_settings (pane);
  gint         time, distance;
  gboolean     second;

  if (event->type != GDK_BUTTON_PRESS || event->button != 1)
    return FALSE;

  g_object_get (settings, "gtk-double-click-time", &time, "gtk-double-click-distance", &distance, NULL);
  second = columns_view->moved_since_click
           && event->time - columns_view->click_time <= (guint32) time
           && ABS (event->x_root - columns_view->click_x) <= distance
           && ABS (event->y_root - columns_view->click_y) <= distance;

  columns_view->click_time = event->time;
  columns_view->click_x = event->x_root;
  columns_view->click_y = event->y_root;
  columns_view->moved_since_click = FALSE;

  if (second)
    thunar_columns_view_activate_selection (columns_view, GTK_WIDGET (thunar_columns_view_get_pane (columns_view, columns_view->active)));
  return second;
}



static void
thunar_columns_view_open_location (ThunarColumnsView *columns_view,
                                   const gchar       *initial_text)
{
  g_signal_emit_by_name (columns_view, "start-open-location", initial_text);
}



static gboolean
thunar_columns_view_get_directory_specific_settings (ThunarColumnsView *columns_view)
{
  gboolean directory_specific_settings;

  g_object_get (THUNAR_STANDARD_VIEW (columns_view)->preferences,
                "misc-directory-specific-settings", &directory_specific_settings, NULL);
  return directory_specific_settings;
}



static void
thunar_columns_view_copy_sort (GtkTreeSortable *source,
                               GtkTreeSortable *target)
{
  GtkSortType order, target_order;
  gint        column, target_column;

  gtk_tree_sortable_get_sort_column_id (source, &column, &order);
  gtk_tree_sortable_get_sort_column_id (target, &target_column, &target_order);
  if (column != target_column || order != target_order)
    gtk_tree_sortable_set_sort_column_id (target, column, order);
}



static void
thunar_columns_view_root_changed (ThunarColumnsView *columns_view)
{
  ThunarFile *current_directory = thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (columns_view));

  if (current_directory != NULL)
    thunar_columns_view_show_directory (THUNAR_STANDARD_VIEW (columns_view), current_directory);
}



/* The last column, if it lists the current directory: this view gets the
 * settings of a folder before the columns change, and they are not for the
 * folder listed until then */
static ThunarStandardView *
thunar_columns_view_get_current_pane (ThunarColumnsView *columns_view)
{
  guint last = columns_view->columns->len - 1;

  if (columns_view->columns->len == 0
      || thunar_columns_view_get_folder (columns_view, last) != thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (columns_view)))
    return NULL;
  return thunar_columns_view_get_pane (columns_view, last);
}



/* Keeps all the columns sorted alike, or just the listed folder if every
 * folder has its own settings */
static void
thunar_columns_view_sort_changed (ThunarColumnsView *columns_view,
                                  GtkTreeSortable   *source)
{
  ThunarStandardView *pane;

  if (columns_view->updating || columns_view->columns->len == 0)
    return;

  columns_view->updating = TRUE;
  if (!thunar_columns_view_get_directory_specific_settings (columns_view))
    {
      thunar_columns_view_copy_sort (source, GTK_TREE_SORTABLE (THUNAR_STANDARD_VIEW (columns_view)->model));
      for (guint n = 0; n < columns_view->columns->len; ++n)
        thunar_columns_view_copy_sort (source, GTK_TREE_SORTABLE (thunar_columns_view_get_pane (columns_view, n)->model));
    }
  else if (source == GTK_TREE_SORTABLE (THUNAR_STANDARD_VIEW (columns_view)->model)
           && (pane = thunar_columns_view_get_current_pane (columns_view)) != NULL)
    {
      thunar_columns_view_copy_sort (source, GTK_TREE_SORTABLE (pane->model));
    }
  columns_view->updating = FALSE;
}



/* Tells the listed folder where folders and hidden files go. The preferences
 * tell all the columns, unless every folder has its own settings. */
static void
thunar_columns_view_placement_changed (ThunarColumnsView *columns_view,
                                       GParamSpec        *pspec,
                                       GObject           *model)
{
  ThunarStandardView *pane = thunar_columns_view_get_current_pane (columns_view);
  gboolean            value;

  if (pane != NULL && thunar_columns_view_get_directory_specific_settings (columns_view))
    {
      g_object_get (model, pspec->name, &value, NULL);
      g_object_set (pane->model, pspec->name, value, NULL);
    }
}



static void
thunar_columns_view_append (ThunarColumnsView *columns_view,
                            ThunarFile        *folder)
{
  ThunarColumnEntry *column = g_new0 (ThunarColumnEntry, 1);
  GtkWidget         *pane = g_object_new (THUNAR_TYPE_COLUMN_PANE, NULL);

  column->view = THUNAR_STANDARD_VIEW (pane);
  g_ptr_array_add (columns_view->columns, column);

  atk_object_set_name (gtk_widget_get_accessible (gtk_bin_get_child (GTK_BIN (pane))), thunar_file_get_display_name (folder));

  thunar_view_set_show_hidden (THUNAR_VIEW (pane), thunar_view_get_show_hidden (THUNAR_VIEW (columns_view)));
  if (!thunar_columns_view_get_directory_specific_settings (columns_view))
    thunar_columns_view_copy_sort (GTK_TREE_SORTABLE (THUNAR_STANDARD_VIEW (columns_view)->model), GTK_TREE_SORTABLE (column->view->model));

  g_signal_connect_swapped (pane, "notify::selected-files", G_CALLBACK (thunar_columns_view_pane_selection_changed), columns_view);
  g_signal_connect_swapped (pane, "notify::loading", G_CALLBACK (thunar_columns_view_select_entered), columns_view);
  g_signal_connect_swapped (pane, "notify::zoom-level", G_CALLBACK (thunar_columns_view_pane_zoom_changed), columns_view);
  g_signal_connect_swapped (pane, "notify::statusbar-text", G_CALLBACK (thunar_columns_view_pane_statusbar_changed), columns_view);
  g_signal_connect_swapped (pane, "change-directory", G_CALLBACK (thunar_navigator_change_directory), columns_view);
  g_signal_connect_swapped (pane, "open-new-tab", G_CALLBACK (thunar_navigator_open_new_tab), columns_view);
  g_signal_connect_swapped (pane, "start-open-location", G_CALLBACK (thunar_columns_view_open_location), columns_view);
  g_signal_connect_swapped (column->view->model, "sort-column-changed", G_CALLBACK (thunar_columns_view_sort_changed), columns_view);
  g_signal_connect_swapped (pane, "pressed", G_CALLBACK (thunar_columns_view_pane_pressed), columns_view);
  g_signal_connect_swapped (pane, "released", G_CALLBACK (thunar_columns_view_queue_arrange), columns_view);
  g_signal_connect_swapped (pane, "step", G_CALLBACK (thunar_columns_view_step), columns_view);
  g_signal_connect_swapped (pane, "activate-selection", G_CALLBACK (thunar_columns_view_activate_selection), columns_view);

  gtk_widget_show (pane);
  thunar_column_strip_append (columns_view->strip, pane);
  thunar_navigator_set_current_directory (THUNAR_NAVIGATOR (pane), folder, FALSE);
}



static void
thunar_columns_view_show_directory (ThunarStandardView *standard_view,
                                    ThunarFile         *directory)
{
  ThunarColumnsView    *columns_view = THUNAR_COLUMNS_VIEW (standard_view);
  g_autoptr (GPtrArray) chain = NULL;
  gboolean              had_focus = gtk_container_get_focus_child (GTK_CONTAINER (columns_view->strip)) != NULL;
  gboolean              keep_active;
  guint                 keep, last;

  columns_view->updating = TRUE;
  g_clear_pointer (&columns_view->contents_loading, g_binding_unbind);

  if (directory == NULL)
    {
      thunar_columns_view_truncate (columns_view, 0);
      columns_view->updating = FALSE;
      return;
    }

  chain = thunar_util_get_folder_chain (directory, thunar_standard_view_get_root (standard_view));
  last = chain->len - 1;

  for (keep = 0; keep < MIN (chain->len, columns_view->columns->len); ++keep)
    if (thunar_columns_view_get_folder (columns_view, keep) != g_ptr_array_index (chain, keep))
      break;
  thunar_columns_view_truncate (columns_view, keep);
  for (guint n = keep; n < chain->len; ++n)
    thunar_columns_view_append (columns_view, g_ptr_array_index (chain, n));

  /* the active column stays if its selection asked for the folder. Otherwise
   * the listed folder gets it, without a selection: a folder opened from
   * elsewhere is not a selected file, and deleting must not reach it. */
  keep_active = columns_view->active + 1 == last
                && thunar_columns_view_get_selected_folder (columns_view, columns_view->active) == directory;
  if (!keep_active)
    columns_view->active = last;

  for (guint n = 0; n < last; ++n)
    if (thunar_columns_view_get_selected_folder (columns_view, n) != g_ptr_array_index (chain, n + 1))
      {
        GList files = { .data = g_ptr_array_index (chain, n + 1) };
        thunar_component_set_selected_files (THUNAR_COMPONENT (thunar_columns_view_get_pane (columns_view, n)), &files);
      }

  /* the listed folder had the next folder of the path selected before */
  if (columns_view->active != last || thunar_columns_view_get_selected_folder (columns_view, last) != NULL)
    thunar_columns_view_unselect_pane (columns_view, last);

  columns_view->contents_loading =
  g_object_bind_property (thunar_columns_view_get_pane (columns_view, last), "loading", columns_view, "loading", G_BINDING_SYNC_CREATE);
  columns_view->updating = FALSE;

  if (had_focus && (!keep_active || gtk_container_get_focus_child (GTK_CONTAINER (columns_view->strip)) == NULL))
    thunar_columns_view_grab_focus (GTK_WIDGET (columns_view));

  thunar_columns_view_selection_updated (columns_view);
}



static ThunarStandardView *
thunar_columns_view_get_selection_view (ThunarStandardView *standard_view)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (standard_view);

  return thunar_columns_view_get_pane (columns_view, columns_view->active);
}



static ThunarStandardView *
thunar_columns_view_activate_contents (ThunarStandardView *standard_view)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (standard_view);
  guint              nth = thunar_columns_view_get_contents (columns_view);

  if (nth != columns_view->active)
    thunar_columns_view_activate (columns_view, nth);
  gtk_widget_grab_focus (GTK_WIDGET (thunar_columns_view_get_pane (columns_view, nth)));

  return thunar_columns_view_get_pane (columns_view, nth);
}



static GList *
thunar_columns_view_get_selected_items (ThunarStandardView *standard_view)
{
  /* tree paths of the empty model of this view */
  return NULL;
}



static void
thunar_columns_view_select_all (ThunarStandardView *standard_view)
{
  ThunarStandardView *pane = thunar_columns_view_activate_contents (standard_view);

  (*THUNAR_STANDARD_VIEW_GET_CLASS (pane)->select_all) (pane);
}



static void
thunar_columns_view_unselect_all (ThunarStandardView *standard_view)
{
  ThunarStandardView *pane = thunar_columns_view_get_selection_view (standard_view);

  (*THUNAR_STANDARD_VIEW_GET_CLASS (pane)->unselect_all) (pane);
}



static void
thunar_columns_view_selection_invert (ThunarStandardView *standard_view)
{
  ThunarStandardView *pane = thunar_columns_view_activate_contents (standard_view);

  (*THUNAR_STANDARD_VIEW_GET_CLASS (pane)->selection_invert) (pane);
}



static void
thunar_columns_view_queue_redraw (ThunarStandardView *standard_view)
{
  gtk_widget_queue_draw (GTK_WIDGET (standard_view));
}



/* The column which lists @file, or the one of the current directory */
static ThunarStandardView *
thunar_columns_view_get_pane_for_file (ThunarColumnsView *columns_view,
                                       ThunarFile        *file)
{
  for (guint n = columns_view->columns->len; n > 0; --n)
    if (thunar_file_is_parent (thunar_columns_view_get_folder (columns_view, n - 1), file))
      return thunar_columns_view_get_pane (columns_view, n - 1);

  return thunar_columns_view_get_pane (columns_view, columns_view->columns->len - 1);
}



static void
thunar_columns_view_set_selected_files_component (ThunarComponent *component,
                                                  GList           *selected_files)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (component);

  if (selected_files != NULL && columns_view->columns->len > 0)
    thunar_component_set_selected_files (THUNAR_COMPONENT (thunar_columns_view_get_pane_for_file (columns_view, selected_files->data)),
                                         selected_files);
}



static void
thunar_columns_view_set_selected_files (ThunarView *view,
                                        GList      *selected_files)
{
  thunar_columns_view_set_selected_files_component (THUNAR_COMPONENT (view), selected_files);
}



static void
thunar_columns_view_set_show_hidden (ThunarView *view,
                                     gboolean    show_hidden)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (view);

  (*parent_view_iface->set_show_hidden) (view, show_hidden);
  for (guint n = 0; n < columns_view->columns->len; ++n)
    thunar_view_set_show_hidden (THUNAR_VIEW (thunar_columns_view_get_pane (columns_view, n)), show_hidden);
}



static void
thunar_columns_view_set_zoom_level (ThunarView     *view,
                                    ThunarZoomLevel zoom_level)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (view);
  guint              last = columns_view->columns->len - 1;

  (*parent_view_iface->set_zoom_level) (view, zoom_level);
  for (guint n = 0; n < columns_view->columns->len; ++n)
    if (n == last || !thunar_columns_view_get_directory_specific_settings (columns_view))
      thunar_view_set_zoom_level (THUNAR_VIEW (thunar_columns_view_get_pane (columns_view, n)), zoom_level);
}



/* Follows the wheel, which changes the column below the pointer */
static void
thunar_columns_view_pane_zoom_changed (ThunarColumnsView *columns_view,
                                       GParamSpec        *pspec,
                                       ThunarView        *pane)
{
  if (!columns_view->updating
      && (!thunar_columns_view_get_directory_specific_settings (columns_view)
          || THUNAR_STANDARD_VIEW (pane) == thunar_columns_view_get_current_pane (columns_view)))
    thunar_view_set_zoom_level (THUNAR_VIEW (columns_view), thunar_view_get_zoom_level (pane));
}



static void
thunar_columns_view_reload (ThunarView *view,
                            gboolean    reload_info)
{
  ThunarColumnsView   *columns_view = THUNAR_COLUMNS_VIEW (view);
  g_autoptr (GPtrArray) panes = g_ptr_array_new_with_free_func (g_object_unref);

  /* the menu shows the settings of this view, which may just have been cleared */
  if (thunar_columns_view_get_directory_specific_settings (columns_view))
    {
      columns_view->updating = TRUE;
      thunar_standard_view_apply_directory_specific_settings (THUNAR_STANDARD_VIEW (columns_view),
                                                              thunar_navigator_get_current_directory (THUNAR_NAVIGATOR (columns_view)));
      columns_view->updating = FALSE;
    }

  /* reloading a folder which is gone changes the columns */
  for (guint n = 0; n < columns_view->columns->len; ++n)
    g_ptr_array_add (panes, g_object_ref (thunar_columns_view_get_pane (columns_view, n)));
  for (guint n = 0; n < panes->len; ++n)
    if (gtk_widget_get_parent (g_ptr_array_index (panes, n)) != NULL)
      thunar_view_reload (g_ptr_array_index (panes, n), reload_info);
}



static gboolean
thunar_columns_view_get_visible_range (ThunarView  *view,
                                       ThunarFile **start_file,
                                       ThunarFile **end_file)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (view);

  if (columns_view->columns->len == 0)
    return FALSE;
  return thunar_view_get_visible_range (THUNAR_VIEW (thunar_columns_view_get_pane (columns_view, columns_view->columns->len - 1)), start_file, end_file);
}



static void
thunar_columns_view_scroll_to_file (ThunarView *view,
                                    ThunarFile *file,
                                    gboolean    select_file,
                                    gboolean    use_align,
                                    gfloat      row_align,
                                    gfloat      col_align)
{
  ThunarColumnsView *columns_view = THUNAR_COLUMNS_VIEW (view);

  if (columns_view->columns->len > 0)
    thunar_view_scroll_to_file (THUNAR_VIEW (thunar_columns_view_get_pane_for_file (columns_view, file)),
                                file, select_file, use_align, row_align, col_align);
}
