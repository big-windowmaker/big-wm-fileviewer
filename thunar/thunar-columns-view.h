/* vi:set et ai sw=2 sts=2 ts=2: */
/*-
 * Copyright (c) 2026 Big WindowMaker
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

#ifndef __THUNAR_COLUMNS_VIEW_H__
#define __THUNAR_COLUMNS_VIEW_H__

#include "thunar/thunar-standard-view.h"

G_BEGIN_DECLS;

/* The File Viewer browser: one column for each folder from the root to the
 * current one. Selecting a folder makes it the current directory, so the
 * selection can be the current directory itself, seen in its parent. */
#define THUNAR_TYPE_COLUMNS_VIEW (thunar_columns_view_get_type ())
G_DECLARE_FINAL_TYPE (ThunarColumnsView, thunar_columns_view, THUNAR, COLUMNS_VIEW, ThunarStandardView)

void
thunar_columns_view_set_root (ThunarColumnsView *columns_view,
                              ThunarFile        *root);
ThunarFile *
thunar_columns_view_get_root (ThunarColumnsView *columns_view);

G_END_DECLS;

#endif /* !__THUNAR_COLUMNS_VIEW_H__ */
