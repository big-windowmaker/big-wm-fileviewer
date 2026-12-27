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

#ifndef __THUNAR_COLUMN_PANE_H__
#define __THUNAR_COLUMN_PANE_H__

#include "thunar/thunar-standard-view.h"

G_BEGIN_DECLS;

/* The files of one folder, as one of the columns of a ThunarColumnsView */
#define THUNAR_TYPE_COLUMN_PANE (thunar_column_pane_get_type ())
G_DECLARE_FINAL_TYPE (ThunarColumnPane, thunar_column_pane, THUNAR, COLUMN_PANE, ThunarStandardView)

gboolean
thunar_column_pane_is_pressed (ThunarColumnPane *pane);
gboolean
thunar_column_pane_set_compact (ThunarColumnPane *pane,
                                gboolean          compact);

G_END_DECLS;

#endif /* !__THUNAR_COLUMN_PANE_H__ */
