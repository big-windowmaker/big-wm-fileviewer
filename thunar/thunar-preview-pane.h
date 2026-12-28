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

#ifndef __THUNAR_PREVIEW_PANE_H__
#define __THUNAR_PREVIEW_PANE_H__

#include "thunar/thunar-enum-types.h"

#include <gtk/gtk.h>

G_BEGIN_DECLS;

#define THUNAR_TYPE_PREVIEW_PANE (thunar_preview_pane_get_type ())
G_DECLARE_FINAL_TYPE (ThunarPreviewPane, thunar_preview_pane, THUNAR, PREVIEW_PANE, GtkScrolledWindow)

/* The thumbnails that the pane shows: enough for its width at twice the scale */
#define THUNAR_PREVIEW_THUMBNAIL_SIZE THUNAR_THUMBNAIL_SIZE_X_LARGE

GtkWidget *
thunar_preview_pane_new (gboolean with_details);
void
thunar_preview_pane_set_files (ThunarPreviewPane *pane,
                               GList             *files);

G_END_DECLS;

#endif /* !__THUNAR_PREVIEW_PANE_H__ */
