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

#define DIVIDER_WIDTH (4)
#define MINIMUM_CELL_WIDTH (80)

/* what scrolls below a drag: so close to the edge, a column in eight steps */
#define SCROLL_EDGE (12)
#define SCROLL_STEPS (8)



static void
thunar_column_strip_get_preferred_width (GtkWidget *widget,
                                         gint      *minimum,
                                         gint      *natural);
static void
thunar_column_strip_get_preferred_height (GtkWidget *widget,
                                          gint      *minimum,
                                          gint      *natural);
static void
thunar_column_strip_size_allocate (GtkWidget     *widget,
                                   GtkAllocation *allocation);
static gboolean
thunar_column_strip_draw (GtkWidget *widget,
                          cairo_t   *cr);
static void
thunar_column_strip_realize (GtkWidget *widget);
static gboolean
thunar_column_strip_button_press_event (GtkWidget      *widget,
                                        GdkEventButton *event);
static gboolean
thunar_column_strip_button_release_event (GtkWidget      *widget,
                                          GdkEventButton *event);
static gboolean
thunar_column_strip_motion_notify_event (GtkWidget      *widget,
                                         GdkEventMotion *event);
static void
thunar_column_strip_remove (GtkContainer *container,
                            GtkWidget    *child);
static void
thunar_column_strip_dispose (GObject *object);



enum
{
  PROP_0,
  PROP_DESIRED_WIDTH,
  N_PROPERTIES
};

struct _ThunarColumnStrip
{
  GtkLayout __parent__;

  /* the cells, in order; the references belong to the container */
  GPtrArray *children;

  /* empty cells after the last child */
  guint n_trailing;

  /* cells laid out, and how many there have to be at least */
  guint n_cells;
  guint n_held;

  gint desired_width;
  gint cell_width;

  /* cell to keep in view when the width changes, or -1, and whether it is
   * to be scrolled to once its size is known */
  gint     shown_cell;
  gboolean show_pending;

  /* pointer offset in the divider being dragged and the cell to its left */
  gboolean resizable;
  gint     drag_cell;
  gdouble  drag_offset;
};

static GParamSpec *strip_props[N_PROPERTIES] = {
  NULL,
};



G_DEFINE_FINAL_TYPE (ThunarColumnStrip, thunar_column_strip, GTK_TYPE_LAYOUT)



static void
thunar_column_strip_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  if (prop_id == PROP_DESIRED_WIDTH)
    g_value_set_int (value, THUNAR_COLUMN_STRIP (object)->desired_width);
  else
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
}



static void
thunar_column_strip_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  if (prop_id == PROP_DESIRED_WIDTH)
    thunar_column_strip_set_desired_width (THUNAR_COLUMN_STRIP (object), g_value_get_int (value));
  else
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
}



static void
thunar_column_strip_class_init (ThunarColumnStripClass *klass)
{
  GObjectClass   *gobject_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *gtkwidget_class = GTK_WIDGET_CLASS (klass);

  gobject_class->dispose = thunar_column_strip_dispose;
  gobject_class->get_property = thunar_column_strip_get_property;
  gobject_class->set_property = thunar_column_strip_set_property;

  gtkwidget_class->get_preferred_width = thunar_column_strip_get_preferred_width;
  gtkwidget_class->get_preferred_height = thunar_column_strip_get_preferred_height;
  gtkwidget_class->size_allocate = thunar_column_strip_size_allocate;
  gtkwidget_class->draw = thunar_column_strip_draw;
  gtkwidget_class->realize = thunar_column_strip_realize;
  gtkwidget_class->button_press_event = thunar_column_strip_button_press_event;
  gtkwidget_class->button_release_event = thunar_column_strip_button_release_event;
  gtkwidget_class->motion_notify_event = thunar_column_strip_motion_notify_event;

  GTK_CONTAINER_CLASS (klass)->remove = thunar_column_strip_remove;

  /**
   * ThunarColumnStrip:desired-width:
   *
   * The width a cell should have. Cells are widened so that they fill the
   * visible area with a whole number of cells.
   **/
  strip_props[PROP_DESIRED_WIDTH] =
  g_param_spec_int ("desired-width", NULL, NULL,
                    MINIMUM_CELL_WIDTH, G_MAXINT, 170,
                    G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, N_PROPERTIES, strip_props);

  gtk_widget_class_set_css_name (gtkwidget_class, "columnstrip");
}



static void
thunar_column_strip_init (ThunarColumnStrip *strip)
{
  strip->children = g_ptr_array_new ();
  strip->desired_width = 170;
  strip->cell_width = 170;
  strip->shown_cell = -1;
  strip->drag_cell = -1;

  gtk_widget_add_events (GTK_WIDGET (strip), GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON1_MOTION_MASK);
}



static void
thunar_column_strip_dispose (GObject *object)
{
  (*G_OBJECT_CLASS (thunar_column_strip_parent_class)->dispose) (object);

  /* the children are removed by then */
  g_clear_pointer (&THUNAR_COLUMN_STRIP (object)->children, g_ptr_array_unref);
}



static void
thunar_column_strip_get_preferred_width (GtkWidget *widget,
                                         gint      *minimum,
                                         gint      *natural)
{
  *minimum = MINIMUM_CELL_WIDTH;
  *natural = THUNAR_COLUMN_STRIP (widget)->desired_width;
}



static void
thunar_column_strip_get_preferred_height (GtkWidget *widget,
                                          gint      *minimum,
                                          gint      *natural)
{
  ThunarColumnStrip *strip = THUNAR_COLUMN_STRIP (widget);
  gint               child_minimum, child_natural;

  *minimum = *natural = 0;
  for (guint n = 0; n < strip->children->len; ++n)
    {
      gtk_widget_get_preferred_height (g_ptr_array_index (strip->children, n), &child_minimum, &child_natural);
      *minimum = MAX (*minimum, child_minimum);
      *natural = MAX (*natural, child_natural);
    }
}



static gint
thunar_column_strip_get_x (ThunarColumnStrip *strip,
                           guint              nth)
{
  gint x = nth * strip->cell_width;

  if (gtk_widget_get_direction (GTK_WIDGET (strip)) == GTK_TEXT_DIR_RTL)
    {
      guint width;
      gtk_layout_get_size (GTK_LAYOUT (strip), &width, NULL);
      return width - x - strip->cell_width;
    }

  return x;
}



static void
thunar_column_strip_size_allocate (GtkWidget     *widget,
                                   GtkAllocation *allocation)
{
  ThunarColumnStrip *strip = THUNAR_COLUMN_STRIP (widget);
  GtkAllocation      child;
  gint               n_visible;

  strip->show_pending |= allocation->width != gtk_widget_get_allocated_width (widget);

  n_visible = MAX (allocation->width / strip->desired_width, 1);
  strip->cell_width = MAX (allocation->width / n_visible, 1);
  strip->n_cells = MAX (strip->children->len + strip->n_trailing, strip->n_held);

  gtk_widget_set_allocation (widget, allocation);
  if (gtk_widget_get_realized (widget))
    gdk_window_move_resize (gtk_widget_get_window (widget), allocation->x, allocation->y, allocation->width, allocation->height);
  gtk_layout_set_size (GTK_LAYOUT (strip), MAX (strip->n_cells * strip->cell_width, (guint) allocation->width), allocation->height);

  child.y = 0;
  child.width = strip->cell_width - (strip->resizable ? DIVIDER_WIDTH : 0);
  child.height = allocation->height;
  for (guint n = 0; n < strip->children->len; ++n)
    {
      child.x = thunar_column_strip_get_x (strip, n);
      if (gtk_widget_get_direction (widget) == GTK_TEXT_DIR_RTL)
        child.x += strip->cell_width - child.width;
      gtk_widget_size_allocate (g_ptr_array_index (strip->children, n), &child);
    }

  if (strip->show_pending && strip->shown_cell >= 0)
    {
      strip->show_pending = FALSE;
      gtk_adjustment_clamp_page (gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (strip)),
                                 thunar_column_strip_get_x (strip, strip->shown_cell),
                                 thunar_column_strip_get_x (strip, strip->shown_cell) + strip->cell_width);
    }
}



static void
thunar_column_strip_realize (GtkWidget *widget)
{
  (*GTK_WIDGET_CLASS (thunar_column_strip_parent_class)->realize) (widget);

  if (THUNAR_COLUMN_STRIP (widget)->resizable)
    {
      g_autoptr (GdkCursor) cursor = gdk_cursor_new_from_name (gtk_widget_get_display (widget), "col-resize");
      gdk_window_set_cursor (gtk_layout_get_bin_window (GTK_LAYOUT (widget)), cursor);
    }
}



static gboolean
thunar_column_strip_draw (GtkWidget *widget,
                          cairo_t   *cr)
{
  ThunarColumnStrip *strip = THUNAR_COLUMN_STRIP (widget);
  GtkStyleContext   *context = gtk_widget_get_style_context (widget);
  gdouble            offset = gtk_adjustment_get_value (gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (strip)));
  gint               width = gtk_widget_get_allocated_width (widget);
  gint               height = gtk_widget_get_allocated_height (widget);
  guint              n = strip->children->len;

  gtk_render_background (context, cr, 0, 0, width, height);

  /* the empty columns, up to the edge of the window */
  if (strip->resizable)
    {
      gtk_style_context_save (context);
      gtk_style_context_add_class (context, "empty-column");
      for (gint x = thunar_column_strip_get_x (strip, n) - offset;
           x < width && x + strip->cell_width > 0;
           x = thunar_column_strip_get_x (strip, ++n) - offset)
        {
          gtk_render_background (context, cr, x, 0, strip->cell_width - DIVIDER_WIDTH, height);
          gtk_render_frame (context, cr, x, 0, strip->cell_width - DIVIDER_WIDTH, height);
        }
      gtk_style_context_restore (context);
    }

  return (*GTK_WIDGET_CLASS (thunar_column_strip_parent_class)->draw) (widget, cr);
}



/* The distance of the pointer from the start of the first cell */
static gdouble
thunar_column_strip_get_distance (ThunarColumnStrip *strip,
                                  gdouble            x)
{
  guint width;

  if (gtk_widget_get_direction (GTK_WIDGET (strip)) != GTK_TEXT_DIR_RTL)
    return x;

  gtk_layout_get_size (GTK_LAYOUT (strip), &width, NULL);
  return width - x;
}



/* The cell whose divider, at its end, is that far from the start */
static gint
thunar_column_strip_get_divider (ThunarColumnStrip *strip,
                                 gdouble            x)
{
  gint cell = (gint) x / strip->cell_width;
  gint inside = (gint) x % strip->cell_width;

  if (!strip->resizable || inside < strip->cell_width - DIVIDER_WIDTH)
    return -1;
  return cell;
}



static gboolean
thunar_column_strip_button_press_event (GtkWidget      *widget,
                                        GdkEventButton *event)
{
  ThunarColumnStrip *strip = THUNAR_COLUMN_STRIP (widget);
  gdouble            distance = thunar_column_strip_get_distance (strip, event->x);

  if (event->window != gtk_layout_get_bin_window (GTK_LAYOUT (widget)) || event->button != 1 || event->type != GDK_BUTTON_PRESS)
    return FALSE;

  strip->drag_cell = thunar_column_strip_get_divider (strip, distance);
  if (strip->drag_cell < 0)
    return FALSE;

  strip->drag_offset = distance - (strip->drag_cell + 1) * strip->cell_width;
  return TRUE;
}



static gboolean
thunar_column_strip_button_release_event (GtkWidget      *widget,
                                          GdkEventButton *event)
{
  ThunarColumnStrip *strip = THUNAR_COLUMN_STRIP (widget);
  gboolean           dragging = strip->drag_cell >= 0;

  strip->drag_cell = -1;
  return dragging;
}



static gboolean
thunar_column_strip_motion_notify_event (GtkWidget      *widget,
                                         GdkEventMotion *event)
{
  ThunarColumnStrip *strip = THUNAR_COLUMN_STRIP (widget);
  gint               width, visible;

  if (strip->drag_cell < 0)
    return FALSE;

  /* all the columns have one width, so the divider follows the pointer by
   * steps: the widths which fill the window with whole columns */
  visible = gtk_widget_get_allocated_width (widget);
  width = (thunar_column_strip_get_distance (strip, event->x) - strip->drag_offset) / (strip->drag_cell + 1);
  thunar_column_strip_set_desired_width (strip, CLAMP (width, MINIMUM_CELL_WIDTH, MAX (visible, MINIMUM_CELL_WIDTH)));

  return TRUE;
}



static void
thunar_column_strip_remove (GtkContainer *container,
                            GtkWidget    *child)
{
  g_ptr_array_remove (THUNAR_COLUMN_STRIP (container)->children, child);
  (*GTK_CONTAINER_CLASS (thunar_column_strip_parent_class)->remove) (container, child);
  gtk_widget_queue_resize (GTK_WIDGET (container));
}



GtkWidget *
thunar_column_strip_new (void)
{
  return g_object_new (THUNAR_TYPE_COLUMN_STRIP, NULL);
}



void
thunar_column_strip_append (ThunarColumnStrip *strip,
                            GtkWidget         *child)
{
  g_ptr_array_add (strip->children, child);
  gtk_layout_put (GTK_LAYOUT (strip), child, 0, 0);
}



void
thunar_column_strip_set_desired_width (ThunarColumnStrip *strip,
                                       gint               width)
{
  if (strip->desired_width == width)
    return;

  strip->desired_width = width;
  gtk_widget_queue_resize (GTK_WIDGET (strip));
  g_object_notify_by_pspec (G_OBJECT (strip), strip_props[PROP_DESIRED_WIDTH]);
}



/* Must be called before the strip is realized */
void
thunar_column_strip_set_resizable (ThunarColumnStrip *strip,
                                   gboolean           resizable)
{
  strip->resizable = resizable;
}



void
thunar_column_strip_set_trailing (ThunarColumnStrip *strip,
                                  guint              n_cells)
{
  if (strip->n_trailing != n_cells)
    {
      strip->n_trailing = n_cells;
      gtk_widget_queue_resize (GTK_WIDGET (strip));
    }
}



/* Scrolls as little as needed to show the cell at @nth, a child or an empty
 * one, and keeps it in view; -1 leaves the position alone */
void
thunar_column_strip_show_cell (ThunarColumnStrip *strip,
                               gint               nth)
{
  strip->shown_cell = nth;
  strip->show_pending = TRUE;
  strip->n_held = 0;
  gtk_widget_queue_resize (GTK_WIDGET (strip));
}



/* Keeps every cell where it is, even if cells after it are gone, until one is
 * to be shown */
void
thunar_column_strip_hold (ThunarColumnStrip *strip)
{
  strip->shown_cell = -1;
  strip->n_held = strip->n_cells;
}



/* Scrolls one step if @pointer is at an edge, for a drag that rests there */
void
thunar_column_strip_scroll_at_edge (ThunarColumnStrip *strip,
                                    GdkDevice         *pointer)
{
  GtkAdjustment *adjustment = gtk_scrollable_get_hadjustment (GTK_SCROLLABLE (strip));
  gint           width = gtk_widget_get_allocated_width (GTK_WIDGET (strip));
  gint           step = MAX (strip->cell_width / SCROLL_STEPS, 1);
  gint           x;

  gdk_window_get_device_position (gtk_widget_get_window (GTK_WIDGET (strip)), pointer, &x, NULL, NULL);
  if (x >= 0 && x < SCROLL_EDGE)
    gtk_adjustment_set_value (adjustment, gtk_adjustment_get_value (adjustment) - step);
  else if (x < width && x >= width - SCROLL_EDGE)
    gtk_adjustment_set_value (adjustment, gtk_adjustment_get_value (adjustment) + step);
}
