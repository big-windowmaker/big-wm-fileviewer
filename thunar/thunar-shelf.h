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


#ifndef __THUNAR_SHELF_H__
#define __THUNAR_SHELF_H__

#include <gtk/gtk.h>

G_BEGIN_DECLS;

/* The File Viewer shelf: icons of favorite files and folders in cells of one
 * size, above a divider which changes how many rows of them are visible. */
#define THUNAR_TYPE_SHELF (thunar_shelf_get_type ())
G_DECLARE_FINAL_TYPE (ThunarShelf, thunar_shelf, THUNAR, SHELF, GtkBox)

GtkWidget *
thunar_shelf_new (void);

GtkWidget *
thunar_shelf_get_status_label (ThunarShelf *shelf);

gint
thunar_shelf_get_rows (ThunarShelf *shelf);
void
thunar_shelf_set_rows (ThunarShelf *shelf,
                       gint         n_rows);

G_END_DECLS;

#endif /* !__THUNAR_SHELF_H__ */
