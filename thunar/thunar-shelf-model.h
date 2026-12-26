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


#ifndef __THUNAR_SHELF_MODEL_H__
#define __THUNAR_SHELF_MODEL_H__

#include "thunar/thunar-file.h"

G_BEGIN_DECLS;

typedef struct
{
  /* where the favorite is, also while it cannot be reached */
  GFile *location;

  /* NULL until the location was found, and while it is missing */
  ThunarFile *file;

  /* position on the shelf; free cells stay between the favorites */
  guint cell;

  /*< private >*/
  GCancellable *lookup;
} ThunarShelfItem;

/* The favorites on the shelf, shared by all windows and kept in the
 * configuration directory. Only references: nothing here touches the files. */
#define THUNAR_TYPE_SHELF_MODEL (thunar_shelf_model_get_type ())
G_DECLARE_FINAL_TYPE (ThunarShelfModel, thunar_shelf_model, THUNAR, SHELF_MODEL, GObject)

ThunarShelfModel *
thunar_shelf_model_get (void);

GPtrArray *
thunar_shelf_model_get_items (ThunarShelfModel *model);
ThunarShelfItem *
thunar_shelf_model_get_item_at (ThunarShelfModel *model,
                                guint             cell);
ThunarShelfItem *
thunar_shelf_model_find (ThunarShelfModel *model,
                         GFile            *location);
void
thunar_shelf_model_add (ThunarShelfModel *model,
                        GList            *locations,
                        guint             cell);
void
thunar_shelf_model_move (ThunarShelfModel *model,
                         ThunarShelfItem  *item,
                         guint             cell);
void
thunar_shelf_model_remove (ThunarShelfModel *model,
                           ThunarShelfItem  *item);
void
thunar_shelf_model_find_missing (ThunarShelfModel *model);

G_END_DECLS;

#endif /* !__THUNAR_SHELF_MODEL_H__ */
