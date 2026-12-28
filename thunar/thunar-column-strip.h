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

#ifndef __THUNAR_COLUMN_STRIP_H__
#define __THUNAR_COLUMN_STRIP_H__

#include <gtk/gtk.h>

G_BEGIN_DECLS;

/* A row of cells of one width, which always fill the visible width with a
 * whole number of cells. Holds the columns, of which the last one takes several
 * cells, and the icons of the path. */
#define THUNAR_TYPE_COLUMN_STRIP (thunar_column_strip_get_type ())
G_DECLARE_FINAL_TYPE (ThunarColumnStrip, thunar_column_strip, THUNAR, COLUMN_STRIP, GtkLayout)

GtkWidget *
thunar_column_strip_new (void);

void
thunar_column_strip_append (ThunarColumnStrip *strip,
                            GtkWidget         *child);
void
thunar_column_strip_set_desired_width (ThunarColumnStrip *strip,
                                       gint               width);
void
thunar_column_strip_set_resizable (ThunarColumnStrip *strip,
                                   gboolean           resizable);
void
thunar_column_strip_set_span (ThunarColumnStrip *strip,
                              GtkWidget         *child,
                              guint              n_cells);
guint
thunar_column_strip_get_span (ThunarColumnStrip *strip,
                              GtkWidget         *child);
guint
thunar_column_strip_get_span_at_pointer (ThunarColumnStrip *strip,
                                         GtkWidget         *child,
                                         GdkDevice         *pointer);
void
thunar_column_strip_set_minimum_width (ThunarColumnStrip *strip,
                                       gint               width);
void
thunar_column_strip_show_child (ThunarColumnStrip *strip,
                                gint               nth);
void
thunar_column_strip_hold (ThunarColumnStrip *strip);
void
thunar_column_strip_scroll_at_edge (ThunarColumnStrip *strip,
                                    GdkDevice         *pointer);

G_END_DECLS;

#endif /* !__THUNAR_COLUMN_STRIP_H__ */
