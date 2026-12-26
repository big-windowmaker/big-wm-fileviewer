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


#ifndef __THUNAR_ICON_PATH_H__
#define __THUNAR_ICON_PATH_H__

#include "thunar/thunar-standard-view.h"

G_BEGIN_DECLS;

/* The File Viewer icon path: one icon for each folder from the root to the
 * current one, followed by the selected files. Above a columns view, every
 * icon stands over the column with its contents and scrolls with it. */
#define THUNAR_TYPE_ICON_PATH (thunar_icon_path_get_type ())
G_DECLARE_FINAL_TYPE (ThunarIconPath, thunar_icon_path, THUNAR, ICON_PATH, GtkScrolledWindow)

GtkWidget *
thunar_icon_path_new (void);

ThunarStandardView *
thunar_icon_path_get_view (ThunarIconPath *icon_path);
void
thunar_icon_path_set_view (ThunarIconPath     *icon_path,
                           ThunarStandardView *view);

G_END_DECLS;

#endif /* !__THUNAR_ICON_PATH_H__ */
