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

/* XfceIconView registers its accessible object with the ATK registry, which
 * GTK 3 no longer asks: a screen reader finds an empty panel. This is the same
 * widget with an accessible object that has the files as children. */

#include "thunar/thunar-icon-list.h"

#include "thunar/thunar-private.h"
#include "thunar/thunar-enum-types.h"

#include <gtk/gtk-a11y.h>
#include <libxfce4util/libxfce4util.h>



#define THUNAR_TYPE_ICON_LIST_ACCESSIBLE (thunar_icon_list_accessible_get_type ())
G_DECLARE_FINAL_TYPE (ThunarIconListAccessible, thunar_icon_list_accessible, THUNAR, ICON_LIST_ACCESSIBLE, GtkContainerAccessible)

#define THUNAR_TYPE_ICON_LIST_ITEM (thunar_icon_list_item_get_type ())
G_DECLARE_FINAL_TYPE (ThunarIconListItem, thunar_icon_list_item, THUNAR, ICON_LIST_ITEM, AtkObject)



static void
thunar_icon_list_accessible_selection_init (AtkSelectionIface *iface);
static void
thunar_icon_list_accessible_component_init (AtkComponentIface *iface);
static void
thunar_icon_list_item_component_init (AtkComponentIface *iface);
static void
thunar_icon_list_item_action_init (AtkActionIface *iface);



struct _ThunarIconList
{
  XfceIconView __parent__;
};

struct _ThunarIconListAccessible
{
  GtkContainerAccessible __parent__;

  /* one place for each row, with its object once a client asked for it; NULL
   * while nobody asks, so that it costs nothing without a screen reader */
  GSequence    *items;
  GtkTreeModel *model;
};

struct _ThunarIconListItem
{
  AtkObject __parent__;

  XfceIconView  *view; /* cleared along with the place */
  GSequenceIter *place;
};



G_DEFINE_TYPE (ThunarIconList, thunar_icon_list, XFCE_TYPE_ICON_VIEW)

G_DEFINE_TYPE_WITH_CODE (ThunarIconListAccessible, thunar_icon_list_accessible, GTK_TYPE_CONTAINER_ACCESSIBLE,
                         G_IMPLEMENT_INTERFACE (ATK_TYPE_COMPONENT, thunar_icon_list_accessible_component_init)
                         G_IMPLEMENT_INTERFACE (ATK_TYPE_SELECTION, thunar_icon_list_accessible_selection_init))

G_DEFINE_TYPE_WITH_CODE (ThunarIconListItem, thunar_icon_list_item, ATK_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (ATK_TYPE_COMPONENT, thunar_icon_list_item_component_init)
                         G_IMPLEMENT_INTERFACE (ATK_TYPE_ACTION, thunar_icon_list_item_action_init))



/* XfceIconView finds no file where one that changed is, like one that got its
 * thumbnail, until it is idle: a click there would be lost */
static gboolean
thunar_icon_list_event (GtkWidget *widget,
                        GdkEvent  *event)
{
  GtkAllocation           allocation;
  gint                    left, top;
  g_autoptr (GtkTreePath) path = NULL;

  if (event->type != GDK_BUTTON_PRESS)
    return GDK_EVENT_PROPAGATE;

  left = gtk_adjustment_get_value (gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (widget)));
  top = gtk_adjustment_get_value (gtk_scrollable_get_vadjustment (GTK_SCROLLABLE (widget)));
  path = xfce_icon_view_get_path_at_pos (XFCE_ICON_VIEW (widget), (gint) event->button.x - left, (gint) event->button.y - top);
  if (path == NULL)
    {
      gtk_widget_get_allocation (widget, &allocation);
      (*GTK_WIDGET_CLASS (thunar_icon_list_parent_class)->size_allocate) (widget, &allocation);
    }

  return GDK_EVENT_PROPAGATE;
}



static void
thunar_icon_list_class_init (ThunarIconListClass *klass)
{
  GTK_WIDGET_CLASS (klass)->event = thunar_icon_list_event;
  gtk_widget_class_set_accessible_type (GTK_WIDGET_CLASS (klass), THUNAR_TYPE_ICON_LIST_ACCESSIBLE);
}



static void
thunar_icon_list_init (ThunarIconList *icon_list)
{
}



GtkWidget *
thunar_icon_list_new (void)
{
  return g_object_new (THUNAR_TYPE_ICON_LIST, NULL);
}



/* The path of a file, NULL once it left the list. Free with gtk_tree_path_free(). */
static GtkTreePath *
thunar_icon_list_item_get_path (ThunarIconListItem *item)
{
  if (item->place == NULL)
    return NULL;
  return gtk_tree_path_new_from_indices (g_sequence_iter_get_position (item->place), -1);
}



static const gchar *
thunar_icon_list_item_get_name (AtkObject *object)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (object);
  GtkTreePath        *path = thunar_icon_list_item_get_path (item);
  GtkTreeModel       *model;
  GtkTreeIter         iter;
  gchar              *name = NULL;

  if (path == NULL)
    return NULL;

  /* the object keeps the text that is returned */
  model = xfce_icon_view_get_model (item->view);
  if (model != NULL && gtk_tree_model_get_iter (model, &iter, path))
    gtk_tree_model_get (model, &iter, THUNAR_COLUMN_NAME, &name, -1);
  g_free (object->name);
  object->name = name;
  gtk_tree_path_free (path);
  return name;
}



static AtkObject *
thunar_icon_list_item_get_parent (AtkObject *object)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (object);

  return item->view != NULL ? gtk_widget_get_accessible (GTK_WIDGET (item->view)) : NULL;
}



static gint
thunar_icon_list_item_get_index_in_parent (AtkObject *object)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (object);

  return item->place != NULL ? g_sequence_iter_get_position (item->place) : -1;
}



/* The area of a file inside the widget, FALSE if it is out of view */
static gboolean
thunar_icon_list_item_get_area (ThunarIconListItem *item,
                                GdkRectangle       *area)
{
  GtkTreePath *path = thunar_icon_list_item_get_path (item);
  gboolean     found;

  found = path != NULL && gtk_widget_get_mapped (GTK_WIDGET (item->view)) && xfce_icon_view_get_cell_area (item->view, path, NULL, area);
  gtk_tree_path_free (path);
  if (!found)
    return FALSE;

  xfce_icon_view_icon_to_widget_coords (item->view, area->x, area->y, &area->x, &area->y);
  return area->x + area->width > 0 && area->x < gtk_widget_get_allocated_width (GTK_WIDGET (item->view))
         && area->y + area->height > 0 && area->y < gtk_widget_get_allocated_height (GTK_WIDGET (item->view));
}



static gboolean
thunar_icon_list_item_is_cursor (ThunarIconListItem *item)
{
  GtkTreePath *cursor;
  gboolean     is_cursor;

  if (item->place == NULL || !xfce_icon_view_get_cursor (item->view, &cursor, NULL))
    return FALSE;
  is_cursor = gtk_tree_path_get_indices (cursor)[0] == g_sequence_iter_get_position (item->place);
  gtk_tree_path_free (cursor);
  return is_cursor;
}



static AtkStateSet *
thunar_icon_list_item_ref_state_set (AtkObject *object)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (object);
  AtkStateSet        *states = atk_state_set_new ();
  GtkTreePath        *path = thunar_icon_list_item_get_path (item);
  GdkRectangle        area;

  if (path == NULL)
    {
      atk_state_set_add_state (states, ATK_STATE_DEFUNCT);
      return states;
    }

  atk_state_set_add_state (states, ATK_STATE_FOCUSABLE);
  atk_state_set_add_state (states, ATK_STATE_SELECTABLE);
  atk_state_set_add_state (states, ATK_STATE_VISIBLE);
  if (gtk_widget_is_sensitive (GTK_WIDGET (item->view)))
    {
      atk_state_set_add_state (states, ATK_STATE_ENABLED);
      atk_state_set_add_state (states, ATK_STATE_SENSITIVE);
    }
  if (thunar_icon_list_item_get_area (item, &area))
    atk_state_set_add_state (states, ATK_STATE_SHOWING);
  if (xfce_icon_view_path_is_selected (item->view, path))
    atk_state_set_add_state (states, ATK_STATE_SELECTED);
  if (gtk_widget_has_focus (GTK_WIDGET (item->view)) && thunar_icon_list_item_is_cursor (item))
    atk_state_set_add_state (states, ATK_STATE_FOCUSED);

  gtk_tree_path_free (path);
  return states;
}



static void
thunar_icon_list_item_class_init (ThunarIconListItemClass *klass)
{
  AtkObjectClass *atkobject_class = ATK_OBJECT_CLASS (klass);

  atkobject_class->get_name = thunar_icon_list_item_get_name;
  atkobject_class->get_parent = thunar_icon_list_item_get_parent;
  atkobject_class->get_index_in_parent = thunar_icon_list_item_get_index_in_parent;
  atkobject_class->ref_state_set = thunar_icon_list_item_ref_state_set;
}



static void
thunar_icon_list_item_init (ThunarIconListItem *item)
{
  atk_object_set_role (ATK_OBJECT (item), ATK_ROLE_ICON);
}



static void
thunar_icon_list_item_get_extents (AtkComponent *component,
                                   gint         *x,
                                   gint         *y,
                                   gint         *width,
                                   gint         *height,
                                   AtkCoordType  coord_type)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (component);
  GdkRectangle        area;
  gint                list_x = 0, list_y = 0;

  if (!thunar_icon_list_item_get_area (item, &area))
    {
      /* what GTK answers for a cell out of view */
      *x = *y = G_MININT;
      *width = *height = 1;
      return;
    }

  if (coord_type != ATK_XY_PARENT)
    atk_component_get_extents (ATK_COMPONENT (gtk_widget_get_accessible (GTK_WIDGET (item->view))),
                               &list_x, &list_y, NULL, NULL, coord_type);
  *x = list_x + area.x;
  *y = list_y + area.y;
  *width = area.width;
  *height = area.height;
}



static gboolean
thunar_icon_list_item_grab_focus (AtkComponent *component)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (component);
  GtkTreePath        *path = thunar_icon_list_item_get_path (item);

  if (path == NULL)
    return FALSE;
  gtk_widget_grab_focus (GTK_WIDGET (item->view));
  xfce_icon_view_set_cursor (item->view, path, NULL, FALSE);
  gtk_tree_path_free (path);
  return TRUE;
}



static void
thunar_icon_list_item_component_init (AtkComponentIface *iface)
{
  iface->get_extents = thunar_icon_list_item_get_extents;
  iface->grab_focus = thunar_icon_list_item_grab_focus;
}



static gboolean
thunar_icon_list_item_activate (gpointer user_data)
{
  ThunarIconListItem *item = THUNAR_ICON_LIST_ITEM (user_data);
  GtkTreePath        *path = thunar_icon_list_item_get_path (item);

  if (path != NULL)
    {
      xfce_icon_view_item_activated (item->view, path);
      gtk_tree_path_free (path);
    }
  return G_SOURCE_REMOVE;
}



static gboolean
thunar_icon_list_item_do_action (AtkAction *action,
                                 gint       nth)
{
  if (nth != 0 || THUNAR_ICON_LIST_ITEM (action)->place == NULL)
    return FALSE;

  /* it can open a dialog, which the caller must not wait for */
  g_idle_add_full (G_PRIORITY_DEFAULT_IDLE, thunar_icon_list_item_activate, g_object_ref (action), g_object_unref);
  return TRUE;
}



static gint
thunar_icon_list_item_get_n_actions (AtkAction *action)
{
  return 1;
}



static const gchar *
thunar_icon_list_item_action_get_name (AtkAction *action,
                                       gint       nth)
{
  return nth == 0 ? "activate" : NULL;
}



static void
thunar_icon_list_item_action_init (AtkActionIface *iface)
{
  iface->do_action = thunar_icon_list_item_do_action;
  iface->get_n_actions = thunar_icon_list_item_get_n_actions;
  iface->get_name = thunar_icon_list_item_action_get_name;
}



static void
thunar_icon_list_accessible_release_item (gpointer data)
{
  ThunarIconListItem *item = data;

  if (item == NULL)
    return;
  item->place = NULL;
  item->view = NULL;
  atk_object_notify_state_change (ATK_OBJECT (item), ATK_STATE_DEFUNCT, TRUE);
  g_object_unref (item);
}



static void
thunar_icon_list_accessible_row_inserted (ThunarIconListAccessible *accessible,
                                          GtkTreePath              *path)
{
  gint nth = gtk_tree_path_get_indices (path)[0];

  if (gtk_tree_path_get_depth (path) != 1)
    return;
  g_sequence_insert_before (g_sequence_get_iter_at_pos (accessible->items, nth), NULL);
  g_signal_emit_by_name (accessible, "children-changed::add", nth, NULL, NULL);
}



static void
thunar_icon_list_accessible_row_deleted (ThunarIconListAccessible *accessible,
                                         GtkTreePath              *path)
{
  gint           nth = gtk_tree_path_get_indices (path)[0];
  GSequenceIter *place;
  AtkObject     *item;

  if (gtk_tree_path_get_depth (path) != 1)
    return;
  place = g_sequence_get_iter_at_pos (accessible->items, nth);
  item = g_sequence_get (place);
  if (item != NULL)
    g_object_ref (item);
  g_sequence_remove (place);
  g_signal_emit_by_name (accessible, "children-changed::remove", nth, item, NULL);
  g_clear_object (&item);
}



static void
thunar_icon_list_accessible_rows_reordered (ThunarIconListAccessible *accessible,
                                            GtkTreePath              *path,
                                            GtkTreeIter              *iter,
                                            gint                     *new_order)
{
  GSequenceIter **places;
  gint            n, n_items = g_sequence_get_length (accessible->items);

  if (gtk_tree_path_get_depth (path) != 0)
    return;

  places = g_new (GSequenceIter *, n_items);
  for (n = 0; n < n_items; n++)
    places[n] = g_sequence_get_iter_at_pos (accessible->items, n);
  for (n = 0; n < n_items; n++)
    g_sequence_move (places[new_order[n]], g_sequence_get_end_iter (accessible->items));
  g_free (places);
}



static void
thunar_icon_list_accessible_clear (ThunarIconListAccessible *accessible)
{
  if (accessible->items == NULL)
    return;
  g_signal_handlers_disconnect_by_data (accessible->model, accessible);
  g_clear_object (&accessible->model);
  g_clear_pointer (&accessible->items, g_sequence_free);
}



static void
thunar_icon_list_accessible_selection_changed (ThunarIconListAccessible *accessible,
                                               XfceIconView             *view)
{
  GtkTreePath *cursor;
  AtkObject   *item;

  if (accessible->items == NULL)
    return;

  g_signal_emit_by_name (accessible, "selection-changed");
  if (gtk_widget_has_focus (GTK_WIDGET (view)) && xfce_icon_view_get_cursor (view, &cursor, NULL))
    {
      item = atk_object_ref_accessible_child (ATK_OBJECT (accessible), gtk_tree_path_get_indices (cursor)[0]);
      if (item != NULL)
        {
          atk_object_notify_state_change (item, ATK_STATE_FOCUSED, TRUE);
          g_signal_emit_by_name (accessible, "active-descendant-changed", item);
          g_object_unref (item);
        }
      gtk_tree_path_free (cursor);
    }
}



static void
thunar_icon_list_accessible_initialize (AtkObject *object,
                                        gpointer   data)
{
  (*ATK_OBJECT_CLASS (thunar_icon_list_accessible_parent_class)->initialize) (object, data);

  object->role = ATK_ROLE_LAYERED_PANE;
  g_signal_connect_object (data, "notify::model", G_CALLBACK (thunar_icon_list_accessible_clear), object, G_CONNECT_SWAPPED);
  g_signal_connect_object (data, "selection-changed", G_CALLBACK (thunar_icon_list_accessible_selection_changed), object, G_CONNECT_SWAPPED);
}



static void
thunar_icon_list_accessible_widget_unset (GtkAccessible *accessible)
{
  thunar_icon_list_accessible_clear (THUNAR_ICON_LIST_ACCESSIBLE (accessible));
  (*GTK_ACCESSIBLE_CLASS (thunar_icon_list_accessible_parent_class)->widget_unset) (accessible);
}



static void
thunar_icon_list_accessible_finalize (GObject *object)
{
  thunar_icon_list_accessible_clear (THUNAR_ICON_LIST_ACCESSIBLE (object));
  (*G_OBJECT_CLASS (thunar_icon_list_accessible_parent_class)->finalize) (object);
}



static gint
thunar_icon_list_accessible_get_n_children (AtkObject *object)
{
  GtkWidget    *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (object));
  GtkTreeModel *model = view != NULL ? xfce_icon_view_get_model (XFCE_ICON_VIEW (view)) : NULL;

  return model != NULL ? gtk_tree_model_iter_n_children (model, NULL) : 0;
}



static AtkObject *
thunar_icon_list_accessible_ref_child (AtkObject *object,
                                       gint       nth)
{
  ThunarIconListAccessible *accessible = THUNAR_ICON_LIST_ACCESSIBLE (object);
  GtkWidget                *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (object));
  ThunarIconListItem       *item;
  GSequenceIter            *place;
  gint                      n;

  if (nth < 0 || nth >= thunar_icon_list_accessible_get_n_children (object))
    return NULL;

  if (accessible->items == NULL)
    {
      accessible->items = g_sequence_new (thunar_icon_list_accessible_release_item);
      for (n = thunar_icon_list_accessible_get_n_children (object); n > 0; n--)
        g_sequence_append (accessible->items, NULL);

      accessible->model = g_object_ref (xfce_icon_view_get_model (XFCE_ICON_VIEW (view)));
      g_signal_connect_swapped (accessible->model, "row-inserted", G_CALLBACK (thunar_icon_list_accessible_row_inserted), accessible);
      g_signal_connect_swapped (accessible->model, "row-deleted", G_CALLBACK (thunar_icon_list_accessible_row_deleted), accessible);
      g_signal_connect_swapped (accessible->model, "rows-reordered", G_CALLBACK (thunar_icon_list_accessible_rows_reordered), accessible);
    }

  place = g_sequence_get_iter_at_pos (accessible->items, nth);
  if (g_sequence_iter_is_end (place))
    return NULL;
  item = g_sequence_get (place);
  if (item == NULL)
    {
      item = g_object_new (THUNAR_TYPE_ICON_LIST_ITEM, NULL);
      item->view = XFCE_ICON_VIEW (view);
      item->place = place;
      g_sequence_set (place, item);
    }
  return g_object_ref (ATK_OBJECT (item));
}



static void
thunar_icon_list_accessible_class_init (ThunarIconListAccessibleClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = thunar_icon_list_accessible_finalize;
  GTK_ACCESSIBLE_CLASS (klass)->widget_unset = thunar_icon_list_accessible_widget_unset;
  ATK_OBJECT_CLASS (klass)->initialize = thunar_icon_list_accessible_initialize;
  ATK_OBJECT_CLASS (klass)->get_n_children = thunar_icon_list_accessible_get_n_children;
  ATK_OBJECT_CLASS (klass)->ref_child = thunar_icon_list_accessible_ref_child;
}



static void
thunar_icon_list_accessible_init (ThunarIconListAccessible *accessible)
{
}



static AtkObject *
thunar_icon_list_accessible_ref_accessible_at_point (AtkComponent *component,
                                                     gint          x,
                                                     gint          y,
                                                     AtkCoordType  coord_type)
{
  GtkWidget   *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (component));
  GtkTreePath *path;
  AtkObject   *item = NULL;
  gint         list_x, list_y;

  if (view == NULL)
    return NULL;

  atk_component_get_extents (component, &list_x, &list_y, NULL, NULL, coord_type);
  path = xfce_icon_view_get_path_at_pos (XFCE_ICON_VIEW (view), x - list_x, y - list_y);
  if (path != NULL)
    {
      item = atk_object_ref_accessible_child (ATK_OBJECT (component), gtk_tree_path_get_indices (path)[0]);
      gtk_tree_path_free (path);
    }
  return item;
}



static void
thunar_icon_list_accessible_component_init (AtkComponentIface *iface)
{
  iface->ref_accessible_at_point = thunar_icon_list_accessible_ref_accessible_at_point;
}



static gboolean
thunar_icon_list_accessible_set_selected (AtkSelection *selection,
                                          gint          nth,
                                          gboolean      selected)
{
  GtkWidget   *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (selection));
  GtkTreePath *path;

  if (view == NULL || nth < 0 || nth >= thunar_icon_list_accessible_get_n_children (ATK_OBJECT (selection)))
    return FALSE;

  path = gtk_tree_path_new_from_indices (nth, -1);
  if (selected)
    xfce_icon_view_select_path (XFCE_ICON_VIEW (view), path);
  else
    xfce_icon_view_unselect_path (XFCE_ICON_VIEW (view), path);
  gtk_tree_path_free (path);
  return TRUE;
}



static gboolean
thunar_icon_list_accessible_add_selection (AtkSelection *selection,
                                           gint          nth)
{
  return thunar_icon_list_accessible_set_selected (selection, nth, TRUE);
}



static gboolean
thunar_icon_list_accessible_clear_selection (AtkSelection *selection)
{
  GtkWidget *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (selection));

  if (view == NULL)
    return FALSE;
  xfce_icon_view_unselect_all (XFCE_ICON_VIEW (view));
  return TRUE;
}



static gboolean
thunar_icon_list_accessible_select_all (AtkSelection *selection)
{
  GtkWidget *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (selection));

  if (view == NULL)
    return FALSE;
  xfce_icon_view_select_all (XFCE_ICON_VIEW (view));
  return TRUE;
}



/* Position of the nth selected file, -1 without one. The number of selected files in @n_selected. */
static gint
thunar_icon_list_accessible_find_selected (AtkSelection *selection,
                                           gint          nth,
                                           gint         *n_selected)
{
  GtkWidget *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (selection));
  GList     *paths;
  gint       position = -1;

  if (view == NULL)
    return -1;

  paths = g_list_sort (xfce_icon_view_get_selected_items (XFCE_ICON_VIEW (view)), (GCompareFunc) (void (*) (void)) gtk_tree_path_compare);
  if (n_selected != NULL)
    *n_selected = g_list_length (paths);
  if (nth >= 0 && g_list_nth (paths, nth) != NULL)
    position = gtk_tree_path_get_indices (g_list_nth_data (paths, nth))[0];
  g_list_free_full (paths, (GDestroyNotify) gtk_tree_path_free);
  return position;
}



static AtkObject *
thunar_icon_list_accessible_ref_selection (AtkSelection *selection,
                                           gint          nth)
{
  return thunar_icon_list_accessible_ref_child (ATK_OBJECT (selection), thunar_icon_list_accessible_find_selected (selection, nth, NULL));
}



static gint
thunar_icon_list_accessible_get_selection_count (AtkSelection *selection)
{
  gint n_selected = 0;

  thunar_icon_list_accessible_find_selected (selection, -1, &n_selected);
  return n_selected;
}



static gboolean
thunar_icon_list_accessible_is_child_selected (AtkSelection *selection,
                                               gint          nth)
{
  GtkWidget   *view = gtk_accessible_get_widget (GTK_ACCESSIBLE (selection));
  GtkTreePath *path;
  gboolean     selected;

  if (view == NULL || nth < 0)
    return FALSE;
  path = gtk_tree_path_new_from_indices (nth, -1);
  selected = xfce_icon_view_path_is_selected (XFCE_ICON_VIEW (view), path);
  gtk_tree_path_free (path);
  return selected;
}



static gboolean
thunar_icon_list_accessible_remove_selection (AtkSelection *selection,
                                              gint          nth)
{
  return thunar_icon_list_accessible_set_selected (selection, thunar_icon_list_accessible_find_selected (selection, nth, NULL), FALSE);
}



static void
thunar_icon_list_accessible_selection_init (AtkSelectionIface *iface)
{
  iface->add_selection = thunar_icon_list_accessible_add_selection;
  iface->clear_selection = thunar_icon_list_accessible_clear_selection;
  iface->ref_selection = thunar_icon_list_accessible_ref_selection;
  iface->get_selection_count = thunar_icon_list_accessible_get_selection_count;
  iface->is_child_selected = thunar_icon_list_accessible_is_child_selected;
  iface->remove_selection = thunar_icon_list_accessible_remove_selection;
  iface->select_all_selection = thunar_icon_list_accessible_select_all;
}
