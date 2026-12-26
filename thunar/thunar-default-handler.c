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


#include "thunar/thunar-default-handler.h"

#include <errno.h>
#include <glib/gstdio.h>

#define GROUP "Default Applications"
#define FOLDER_TYPE "inode/directory"
#define DESKTOP_ID PACKAGE_NAME ".desktop"



/* $XDG_CONFIG_HOME/<desktop>-mimeapps.list comes before all the other lists */
static gchar *
thunar_default_handler_get_path (void)
{
  const gchar      *desktops = g_getenv ("XDG_CURRENT_DESKTOP");
  g_auto (GStrv)    names = g_strsplit (desktops != NULL ? desktops : "", ":", -1);
  g_autofree gchar *name = NULL;
  g_autofree gchar *file_name = NULL;

  if (names[0] == NULL || *names[0] == '\0' || strchr (names[0], G_DIR_SEPARATOR) != NULL)
    return NULL;

  name = g_ascii_strdown (names[0], -1);
  file_name = g_strconcat (name, "-mimeapps.list", NULL);
  return g_build_filename (g_get_user_config_dir (), file_name, NULL);
}



static GKeyFile *
thunar_default_handler_load (const gchar *path,
                             GError     **error)
{
  g_autoptr (GKeyFile) list = g_key_file_new ();
  g_autoptr (GError)   load_error = NULL;

  g_key_file_set_list_separator (list, ';');
  if (!g_key_file_load_from_file (list, path, G_KEY_FILE_KEEP_COMMENTS | G_KEY_FILE_KEEP_TRANSLATIONS, &load_error)
      && !g_error_matches (load_error, G_FILE_ERROR, G_FILE_ERROR_NOENT))
    {
      g_propagate_error (error, g_steal_pointer (&load_error));
      return NULL;
    }

  return g_steal_pointer (&list);
}



gboolean
thunar_default_handler_is_supported (void)
{
  g_autofree gchar *path = thunar_default_handler_get_path ();

  return path != NULL;
}



gboolean
thunar_default_handler_get_active (void)
{
  g_autofree gchar    *path = thunar_default_handler_get_path ();
  g_autoptr (GKeyFile) list = path != NULL ? thunar_default_handler_load (path, NULL) : NULL;
  g_auto (GStrv)       handlers = list != NULL ? g_key_file_get_string_list (list, GROUP, FOLDER_TYPE, NULL, NULL) : NULL;

  return handlers != NULL && g_strcmp0 (handlers[0], DESKTOP_ID) == 0;
}



/* This program goes before the handlers already listed, so leaving gives back
 * what was there, and a file that this function created goes away */
gboolean
thunar_default_handler_set_active (gboolean active,
                                   GError **error)
{
  g_autofree gchar     *path = thunar_default_handler_get_path ();
  g_autoptr (GKeyFile)  list = NULL;
  g_autoptr (GPtrArray) handlers = g_ptr_array_new ();
  g_auto (GStrv)        previous = NULL;
  g_auto (GStrv)        keys = NULL;
  g_auto (GStrv)        groups = NULL;
  g_autofree gchar     *comment = NULL;

  g_return_val_if_fail (path != NULL, FALSE);

  list = thunar_default_handler_load (path, error);
  if (list == NULL)
    return FALSE;

  if (active)
    g_ptr_array_add (handlers, DESKTOP_ID);
  previous = g_key_file_get_string_list (list, GROUP, FOLDER_TYPE, NULL, NULL);
  for (guint n = 0; previous != NULL && previous[n] != NULL; ++n)
    if (g_strcmp0 (previous[n], DESKTOP_ID) != 0)
      g_ptr_array_add (handlers, previous[n]);

  if (handlers->len > 0)
    {
      g_key_file_set_string_list (list, GROUP, FOLDER_TYPE, (const gchar *const *) handlers->pdata, handlers->len);
    }
  else
    {
      g_key_file_remove_key (list, GROUP, FOLDER_TYPE, NULL);
      keys = g_key_file_get_keys (list, GROUP, NULL, NULL);
      if (keys != NULL && keys[0] == NULL)
        g_key_file_remove_group (list, GROUP, NULL);
    }

  groups = g_key_file_get_groups (list, NULL);
  comment = g_key_file_get_comment (list, NULL, NULL, NULL);
  if (groups[0] == NULL && comment == NULL)
    {
      if (g_unlink (path) == 0 || errno == ENOENT)
        return TRUE;
      g_set_error_literal (error, G_FILE_ERROR, g_file_error_from_errno (errno), g_strerror (errno));
      return FALSE;
    }

  g_mkdir_with_parents (g_get_user_config_dir (), 0700);
  return g_key_file_save_to_file (list, path, error);
}
