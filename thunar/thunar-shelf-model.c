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


#include "thunar/thunar-dialogs.h"
#include "thunar/thunar-gio-extensions.h"
#include "thunar/thunar-shelf-model.h"

#include <errno.h>
#include <glib/gstdio.h>
#include <libxfce4util/libxfce4util.h>



static void
thunar_shelf_model_finalize (GObject *object);
static void
thunar_shelf_model_file_changed (ThunarShelfModel *model,
                                 ThunarFile       *file);
static void
thunar_shelf_model_file_destroy (ThunarShelfModel *model,
                                 ThunarFile       *file);



enum
{
  CHANGED,
  LAST_SIGNAL
};

struct _ThunarShelfModel
{
  GObject __parent__;

  /* ThunarShelfItem, in no particular order */
  GPtrArray *items;

  /* the saved favorites could not be read, and stay as they are */
  gboolean unreadable;

  GVolumeMonitor *volume_monitor;
};

static guint shelf_model_signals[LAST_SIGNAL];



G_DEFINE_FINAL_TYPE (ThunarShelfModel, thunar_shelf_model, G_TYPE_OBJECT)



static void
thunar_shelf_model_class_init (ThunarShelfModelClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = thunar_shelf_model_finalize;

  /* The favorites, their cells or whether they can be reached changed */
  shelf_model_signals[CHANGED] = g_signal_new (I_ ("changed"), G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                                               0, NULL, NULL, NULL, G_TYPE_NONE, 0);
}



static void
thunar_shelf_model_set_file (ThunarShelfModel *model,
                             ThunarShelfItem  *item,
                             ThunarFile       *file)
{
  if (item->file != NULL)
    {
      thunar_file_unwatch (item->file);
      g_signal_handlers_disconnect_by_data (item->file, model);
      g_clear_object (&item->file);
    }

  if (file != NULL)
    {
      item->file = g_object_ref (file);
      thunar_file_watch (file);
      g_signal_connect_swapped (file, "changed", G_CALLBACK (thunar_shelf_model_file_changed), model);
      g_signal_connect_swapped (file, "destroy", G_CALLBACK (thunar_shelf_model_file_destroy), model);
    }
}



static void
thunar_shelf_model_item_free (ThunarShelfModel *model,
                              ThunarShelfItem  *item)
{
  g_cancellable_cancel (item->lookup);
  g_clear_object (&item->lookup);
  thunar_shelf_model_set_file (model, item, NULL);
  g_object_unref (item->location);
  g_free (item);
}



static void
thunar_shelf_model_finalize (GObject *object)
{
  ThunarShelfModel *model = THUNAR_SHELF_MODEL (object);

  g_signal_handlers_disconnect_by_data (model->volume_monitor, model);
  g_object_unref (model->volume_monitor);
  for (guint n = 0; n < model->items->len; ++n)
    thunar_shelf_model_item_free (model, g_ptr_array_index (model->items, n));
  g_ptr_array_unref (model->items);

  (*G_OBJECT_CLASS (thunar_shelf_model_parent_class)->finalize) (object);
}



static gchar *
thunar_shelf_model_get_path (gboolean create)
{
  return xfce_resource_save_location (XFCE_RESOURCE_CONFIG, CONFIG_DIR_NAME "/shelf", create);
}



static gint
thunar_shelf_model_compare_cells (gconstpointer a,
                                  gconstpointer b)
{
  const ThunarShelfItem *item_a = *(ThunarShelfItem *const *) a;
  const ThunarShelfItem *item_b = *(ThunarShelfItem *const *) b;

  return item_a->cell < item_b->cell ? -1 : item_a->cell > item_b->cell;
}



/* One line for each favorite: its cell and its URI */
static void
thunar_shelf_model_save (ThunarShelfModel *model)
{
  g_autoptr (GString) text = g_string_new (NULL);
  g_autoptr (GError)  error = NULL;
  g_autofree gchar   *path = thunar_shelf_model_get_path (TRUE);
  g_autofree gchar   *new_path = NULL;

  if (model->unreadable)
    return;

  g_ptr_array_sort (model->items, thunar_shelf_model_compare_cells);
  for (guint n = 0; n < model->items->len; ++n)
    {
      const ThunarShelfItem *item = g_ptr_array_index (model->items, n);
      g_autofree gchar      *uri = g_file_get_uri (item->location);

      g_string_append_printf (text, "%u %s\n", item->cell, uri);
    }

  if (path == NULL)
    {
      g_warning ("There is no directory to save the shelf in");
      return;
    }

  /* replaced at once, without the wait for the disk that G_FILE_SET_CONTENTS_CONSISTENT adds */
  new_path = g_strconcat (path, ".new", NULL);
  if (!g_file_set_contents_full (new_path, text->str, text->len, G_FILE_SET_CONTENTS_NONE, 0600, &error))
    g_warning ("Failed to save the shelf: %s", error->message);
  else if (g_rename (new_path, path) != 0)
    g_warning ("Failed to save the shelf: %s", g_strerror (errno));
}



static void
thunar_shelf_model_changed (ThunarShelfModel *model)
{
  thunar_shelf_model_save (model);
  g_signal_emit (model, shelf_model_signals[CHANGED], 0);
}



ThunarShelfItem *
thunar_shelf_model_find (ThunarShelfModel *model,
                         GFile            *location)
{
  for (guint n = 0; n < model->items->len; ++n)
    {
      ThunarShelfItem *item = g_ptr_array_index (model->items, n);
      if (g_file_equal (item->location, location))
        return item;
    }
  return NULL;
}



/* Follows a favorite which was renamed or moved in the file manager */
static void
thunar_shelf_model_file_changed (ThunarShelfModel *model,
                                 ThunarFile       *file)
{
  for (guint n = 0; n < model->items->len; ++n)
    {
      ThunarShelfItem *item = g_ptr_array_index (model->items, n);

      if (item->file == file && !g_file_equal (item->location, thunar_file_get_file (file)))
        {
          g_set_object (&item->location, thunar_file_get_file (file));
          thunar_shelf_model_changed (model);
          return;
        }
    }
}



/* The favorite stays on the shelf: its volume may come back */
static void
thunar_shelf_model_file_destroy (ThunarShelfModel *model,
                                 ThunarFile       *file)
{
  for (guint n = 0; n < model->items->len; ++n)
    {
      ThunarShelfItem *item = g_ptr_array_index (model->items, n);
      if (item->file == file)
        thunar_shelf_model_set_file (model, item, NULL);
    }
  g_signal_emit (model, shelf_model_signals[CHANGED], 0);
}



typedef struct
{
  ThunarShelfModel *model;
  GCancellable     *cancellable;
} ShelfLookup;

static void
thunar_shelf_model_lookup_ready (GFile      *location,
                                 ThunarFile *file,
                                 GError     *error,
                                 gpointer    user_data)
{
  ShelfLookup *lookup = user_data;

  /* the item is gone when its lookup was cancelled */
  if (!g_cancellable_is_cancelled (lookup->cancellable))
    {
      for (guint n = 0; n < lookup->model->items->len; ++n)
        {
          ThunarShelfItem *item = g_ptr_array_index (lookup->model->items, n);
          if (item->lookup == lookup->cancellable)
            {
              g_clear_object (&item->lookup);
              thunar_shelf_model_set_file (lookup->model, item, error == NULL ? file : NULL);
              g_signal_emit (lookup->model, shelf_model_signals[CHANGED], 0);
              break;
            }
        }
    }

  g_object_unref (lookup->cancellable);
  g_object_unref (lookup->model);
  g_free (lookup);
}



static void
thunar_shelf_model_lookup_found (GObject      *object,
                                 GAsyncResult *result,
                                 gpointer      user_data)
{
  g_autoptr (GError)    error = NULL;
  g_autoptr (GFileInfo) info = g_file_query_info_finish (G_FILE (object), result, &error);
  ShelfLookup          *lookup = user_data;

  /* a remote folder is mounted when it is opened */
  if (info != NULL || g_error_matches (error, G_IO_ERROR, G_IO_ERROR_NOT_MOUNTED))
    thunar_file_get_async (G_FILE (object), lookup->cancellable, thunar_shelf_model_lookup_ready, lookup);
  else
    thunar_shelf_model_lookup_ready (G_FILE (object), NULL, error, lookup);
}



/* Asks the file system first: a window which was in a folder of a removed volume
 * keeps its ThunarFile in the cache that thunar_file_get_async() answers from */
static void
thunar_shelf_model_look_up (ThunarShelfModel *model,
                            ThunarShelfItem  *item)
{
  ShelfLookup *lookup;

  if (item->file != NULL || item->lookup != NULL)
    return;

  item->lookup = g_cancellable_new ();
  lookup = g_new (ShelfLookup, 1);
  lookup->model = g_object_ref (model);
  lookup->cancellable = g_object_ref (item->lookup);
  g_file_query_info_async (item->location, G_FILE_ATTRIBUTE_STANDARD_TYPE, G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS,
                           G_PRIORITY_DEFAULT, item->lookup, thunar_shelf_model_lookup_found, lookup);
}



static ThunarShelfItem *
thunar_shelf_model_insert (ThunarShelfModel *model,
                           GFile            *location,
                           guint             cell)
{
  ThunarShelfItem *item = g_new0 (ThunarShelfItem, 1);

  item->location = g_object_ref (location);
  item->cell = cell;
  g_ptr_array_add (model->items, item);
  thunar_shelf_model_look_up (model, item);

  return item;
}



/* The files below a mount which went away are not reported one by one */
static void
thunar_shelf_model_mount_removed (ThunarShelfModel *model,
                                  GMount           *mount)
{
  g_autoptr (GFile) root = g_mount_get_root (mount);
  gboolean          changed = FALSE;

  for (guint n = 0; n < model->items->len; ++n)
    {
      ThunarShelfItem *item = g_ptr_array_index (model->items, n);
      if (g_file_equal (item->location, root) || g_file_has_prefix (item->location, root))
        {
          thunar_shelf_model_set_file (model, item, NULL);
          thunar_shelf_model_look_up (model, item);
          changed = TRUE;
        }
    }
  if (changed)
    g_signal_emit (model, shelf_model_signals[CHANGED], 0);
}



static void
thunar_shelf_model_show_load_error (gpointer user_data)
{
  g_autoptr (GError) error = user_data;

  thunar_dialogs_show_error (NULL, error, _("Failed to read the shelf. It stays as it was saved, and favorites added now are not kept"));
}



static void
thunar_shelf_model_load (ThunarShelfModel *model)
{
  g_autoptr (GError) error = NULL;
  g_autofree gchar  *path = thunar_shelf_model_get_path (FALSE);
  g_autofree gchar  *contents = NULL;
  g_auto (GStrv)     lines = NULL;

  if (path == NULL || !g_file_get_contents (path, &contents, NULL, &error))
    {
      /* the first shelf has the home folder */
      if (error == NULL || g_error_matches (error, G_FILE_ERROR, G_FILE_ERROR_NOENT))
        {
          g_autoptr (GFile) home = thunar_g_file_new_for_home ();
          thunar_shelf_model_insert (model, home, 0);
        }
      else
        {
          model->unreadable = TRUE;
          g_idle_add_once (thunar_shelf_model_show_load_error, g_steal_pointer (&error));
        }
      return;
    }

  lines = g_strsplit (contents, "\n", -1);
  for (gchar **line = lines; *line != NULL; ++line)
    {
      gchar   *uri;
      guint64  cell = g_ascii_strtoull (*line, &uri, 10);

      if (**line == '\0')
        continue;

      if (uri == *line || *uri != ' ' || !g_uri_is_valid (uri + 1, G_URI_FLAGS_ENCODED, NULL)
          || cell > G_MAXUINT16 || thunar_shelf_model_get_item_at (model, cell) != NULL)
        g_warning ("Ignored a line of the shelf: %s", *line);
      else
        {
          g_autoptr (GFile) location = g_file_new_for_uri (uri + 1);
          thunar_shelf_model_insert (model, location, cell);
        }
    }
}



static void
thunar_shelf_model_init (ThunarShelfModel *model)
{
  model->items = g_ptr_array_new ();

  model->volume_monitor = g_volume_monitor_get ();
  g_signal_connect_swapped (model->volume_monitor, "mount-added", G_CALLBACK (thunar_shelf_model_find_missing), model);
  g_signal_connect_swapped (model->volume_monitor, "mount-removed", G_CALLBACK (thunar_shelf_model_mount_removed), model);

  thunar_shelf_model_load (model);
}



/* Returns a new reference to the one model */
ThunarShelfModel *
thunar_shelf_model_get (void)
{
  static ThunarShelfModel *model = NULL;

  if (model != NULL)
    return g_object_ref (model);

  model = g_object_new (THUNAR_TYPE_SHELF_MODEL, NULL);
  g_object_add_weak_pointer (G_OBJECT (model), (gpointer *) &model);
  return model;
}



GPtrArray *
thunar_shelf_model_get_items (ThunarShelfModel *model)
{
  return model->items;
}



ThunarShelfItem *
thunar_shelf_model_get_item_at (ThunarShelfModel *model,
                                guint             cell)
{
  for (guint n = 0; n < model->items->len; ++n)
    {
      ThunarShelfItem *item = g_ptr_array_index (model->items, n);
      if (item->cell == cell)
        return item;
    }
  return NULL;
}



/* Puts the GFiles of @locations in the first free cells from @cell on. One which
 * is on the shelf already goes there instead of getting a second icon. */
void
thunar_shelf_model_add (ThunarShelfModel *model,
                        GList            *locations,
                        guint             cell)
{
  for (GList *lp = locations; lp != NULL; lp = lp->next)
    {
      ThunarShelfItem *item = thunar_shelf_model_find (model, lp->data);
      ThunarShelfItem *other;

      while ((other = thunar_shelf_model_get_item_at (model, cell)) != NULL && other != item)
        ++cell;

      if (item == NULL)
        thunar_shelf_model_insert (model, lp->data, cell);
      else
        item->cell = cell;
    }
  thunar_shelf_model_changed (model);
}



/* Moves @item to @cell, and what is there to the place of @item */
void
thunar_shelf_model_move (ThunarShelfModel *model,
                         ThunarShelfItem  *item,
                         guint             cell)
{
  ThunarShelfItem *other = thunar_shelf_model_get_item_at (model, cell);

  if (other == item)
    return;
  if (other != NULL)
    other->cell = item->cell;
  item->cell = cell;
  thunar_shelf_model_changed (model);
}



void
thunar_shelf_model_remove (ThunarShelfModel *model,
                           ThunarShelfItem  *item)
{
  g_ptr_array_remove (model->items, item);
  thunar_shelf_model_item_free (model, item);
  thunar_shelf_model_changed (model);
}



/* Looks again for the favorites which could not be reached */
void
thunar_shelf_model_find_missing (ThunarShelfModel *model)
{
  for (guint n = 0; n < model->items->len; ++n)
    thunar_shelf_model_look_up (model, g_ptr_array_index (model->items, n));
}
