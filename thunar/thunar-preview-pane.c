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

/* What the selected file looks like, and its properties below. The picture is
 * the thumbnail of the file, the image itself without one, the beginning of a
 * text, or the icon of everything else. */

#include "thunar/thunar-preview-pane.h"

#include "thunar/thunar-dialogs.h"
#include "thunar/thunar-file.h"
#include "thunar/thunar-gio-extensions.h"
#include "thunar/thunar-gtk-extensions.h"
#include "thunar/thunar-icon-factory.h"
#include "thunar/thunar-io-jobs.h"
#include "thunar/thunar-pango-extensions.h"
#include "thunar/thunar-preferences.h"
#include "thunar/thunar-private.h"
#include "thunar/thunar-user.h"

#include <libxfce4util/libxfce4util.h>



#define PANE_WIDTH (270)
#define PICTURE_HEIGHT (220)
#define PICTURE_MARGIN (10)
#define ICON_SIZE (128)

/* pixels of the largest side of a picture in memory: twice the area it is shown in */
#define PICTURE_SIZE (512)

/* a page of text at the size of the picture */
#define TEXT_BYTES (4096)

/* Milliseconds before a thumbnail is asked for: the arrow keys go through many files */
#define THUMBNAIL_DELAY (80)



typedef enum
{
  ROW_PATH,
  ROW_SIZE,
  ROW_TYPE,
  ROW_DIMENSIONS,
  ROW_CONTENTS,
  ROW_LINK_TARGET,
  ROW_ORIGINAL_PATH,
  ROW_DELETED,
  ROW_MODIFIED,
  ROW_CREATED,
  ROW_ACCESSED,
  ROW_EXTENSION,
  N_ROWS,
} PreviewRow;

static const gchar *const row_names[N_ROWS] = {
  [ROW_PATH] = N_ ("Path"),
  [ROW_SIZE] = N_ ("Size"),
  [ROW_TYPE] = N_ ("Type"),
  [ROW_DIMENSIONS] = N_ ("Dimensions"),
  [ROW_CONTENTS] = N_ ("Contents"),
  [ROW_LINK_TARGET] = N_ ("Link to"),
  [ROW_ORIGINAL_PATH] = N_ ("Original path"),
  [ROW_DELETED] = N_ ("Deleted"),
  [ROW_MODIFIED] = N_ ("Modified"),
  [ROW_CREATED] = N_ ("Created"),
  [ROW_ACCESSED] = N_ ("Accessed"),
  [ROW_EXTENSION] = N_ ("Extension"),
};

/* in the order of the bits of a mode, from the highest one */
static const gchar *const class_names[] = { N_ ("Owner"), N_ ("Group"), N_ ("Others") };
static const gchar *const access_names[] = { N_ ("Read"), N_ ("Write"), N_ ("Execute") };
static const gchar *const access_letters[] = { "R", "W", "X" };

#define N_MODE_BITS (9)

struct _ThunarPreviewPane
{
  GtkScrolledWindow __parent__;

  ThunarPreferences *preferences;

  GtkWidget *picture;
  GtkWidget *name_label;
  GtkWidget *summary_label;

  /* NULL in a pane without details */
  GtkWidget *general;
  GtkWidget *row_labels[N_ROWS];
  GtkWidget *row_values[N_ROWS];

  GtkWidget *permissions;
  GtkWidget *permissions_grid;
  GtkWidget *mode_buttons[N_MODE_BITS];
  GtkWidget *mode_label;
  GtkWidget *octal_entry;
  GtkWidget *owner_label;
  GtkWidget *group_combo;

  /* the file shown, or NULL when there are several */
  ThunarFile *file;

  /* the picture in pixels of the device, or the text that takes its place */
  cairo_surface_t *surface;
  gchar           *text;

  /* what the picture was made of, to tell a new content from other changes */
  guint64 content_date;
  guint64 content_size;

  /* stops what is being read for the file shown */
  GCancellable *cancellable;
  guint         thumbnail_id;

  /* pixels of the image in the file, 0 while they are not known */
  gint     image_width;
  gint     image_height;
  gboolean image_needed;

  /* set while the widgets take the permissions of the file */
  gboolean updating;

  /* counts the files of the folder shown, or NULL */
  ThunarJob *count_job;

  ThunarJob  *job;
  ThunarFile *job_file;

  /* the control which began the job and gets the focus back after it, or NULL */
  GtkWidget *job_control;
};



G_DEFINE_FINAL_TYPE (ThunarPreviewPane, thunar_preview_pane, GTK_TYPE_SCROLLED_WINDOW)



static void
thunar_preview_pane_show_icon (ThunarPreviewPane *pane);
static void
thunar_preview_pane_update_details (ThunarPreviewPane *pane);



static void
thunar_preview_pane_stop (ThunarPreviewPane *pane)
{
  g_cancellable_cancel (pane->cancellable);
  g_clear_object (&pane->cancellable);
  g_clear_handle_id (&pane->thumbnail_id, g_source_remove);
}



static void
thunar_preview_pane_stop_count (ThunarPreviewPane *pane)
{
  if (pane->count_job == NULL)
    return;

  g_signal_handlers_disconnect_by_data (pane->count_job, pane);
  g_clear_object (&pane->count_job);
}



/* Takes the ownership of the text and a reference on the surface, one of them NULL */
static void
thunar_preview_pane_set_picture (ThunarPreviewPane *pane,
                                 cairo_surface_t   *surface,
                                 gchar             *text)
{
  GtkStyleContext *context = gtk_widget_get_style_context (pane->picture);

  g_clear_pointer (&pane->surface, cairo_surface_destroy);
  g_free (pane->text);
  pane->surface = surface;
  pane->text = text;

  if (text != NULL)
    gtk_style_context_add_class (context, "page");
  else
    gtk_style_context_remove_class (context, "page");
  gtk_widget_queue_draw (pane->picture);
}



static void
thunar_preview_pane_set_pixbuf (ThunarPreviewPane *pane,
                                GdkPixbuf         *pixbuf)
{
  thunar_preview_pane_set_picture (pane, gdk_cairo_surface_create_from_pixbuf (pixbuf, 1, gtk_widget_get_window (pane->picture)), NULL);
}



static gboolean
thunar_preview_pane_draw_picture (GtkWidget         *picture,
                                  cairo_t           *cr,
                                  ThunarPreviewPane *pane)
{
  GtkStyleContext *context = gtk_widget_get_style_context (picture);
  gint             width = gtk_widget_get_allocated_width (picture) - 2 * PICTURE_MARGIN;
  gint             height = gtk_widget_get_allocated_height (picture) - 2 * PICTURE_MARGIN;
  gdouble          scale = 1.0 / gtk_widget_get_scale_factor (picture);
  gint             surface_width, surface_height;

  if (width <= 0 || height <= 0)
    return FALSE;

  cairo_translate (cr, PICTURE_MARGIN, PICTURE_MARGIN);
  if (pane->text != NULL)
    {
      g_autoptr (PangoLayout) layout = gtk_widget_create_pango_layout (picture, pane->text);
      g_autoptr (PangoFontDescription) font = pango_font_description_from_string ("monospace 7");

      gtk_render_background (context, cr, 0, 0, width, height);
      gtk_render_frame (context, cr, 0, 0, width, height);

      pango_layout_set_font_description (layout, font);
      cairo_rectangle (cr, PICTURE_MARGIN, PICTURE_MARGIN, width - 2 * PICTURE_MARGIN, height - 2 * PICTURE_MARGIN);
      cairo_clip (cr);
      gtk_render_layout (context, cr, PICTURE_MARGIN, PICTURE_MARGIN, layout);
    }
  else if (pane->surface != NULL)
    {
      surface_width = cairo_image_surface_get_width (pane->surface);
      surface_height = cairo_image_surface_get_height (pane->surface);
      scale = MIN (scale, MIN ((gdouble) width / surface_width, (gdouble) height / surface_height));

      cairo_translate (cr, (gint) ((width - surface_width * scale) / 2), (gint) ((height - surface_height * scale) / 2));
      cairo_scale (cr, scale, scale);
      cairo_set_source_surface (cr, pane->surface, 0, 0);
      cairo_paint (cr);
    }

  return FALSE;
}



/* The text of a line for the user, hidden while there is none */
static void
thunar_preview_pane_set_row (ThunarPreviewPane *pane,
                             PreviewRow         row,
                             const gchar       *text)
{
  gboolean visible = text != NULL && *text != '\0';

  gtk_label_set_text (GTK_LABEL (pane->row_values[row]), visible ? text : "");
  gtk_widget_set_tooltip_text (pane->row_values[row], visible ? text : NULL);
  gtk_widget_set_visible (pane->row_labels[row], visible);
  gtk_widget_set_visible (pane->row_values[row], visible);
}



static void
thunar_preview_pane_update_dimensions (ThunarPreviewPane *pane)
{
  g_autofree gchar *text = NULL;

  if (pane->general == NULL)
    return;
  if (pane->image_width > 0)
    /* TRANSLATORS: the width and the height of an image */
    text = g_strdup_printf (_("%d × %d pixels"), pane->image_width, pane->image_height);
  thunar_preview_pane_set_row (pane, ROW_DIMENSIONS, text);
}



static void
thunar_preview_pane_pixbuf_ready (GObject      *stream,
                                  GAsyncResult *result,
                                  gpointer      user_data)
{
  g_autoptr (ThunarPreviewPane) pane = THUNAR_PREVIEW_PANE (user_data);
  g_autoptr (GdkPixbuf) pixbuf = NULL;
  g_autoptr (GdkPixbuf) oriented = NULL;
  g_autoptr (GError) error = NULL;

  pixbuf = gdk_pixbuf_new_from_stream_finish (result, &error);
  if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    return;

  if (pixbuf == NULL)
    {
      thunar_preview_pane_show_icon (pane);
      return;
    }

  oriented = gdk_pixbuf_apply_embedded_orientation (pixbuf);
  thunar_preview_pane_set_pixbuf (pane, oriented);
}



/* A drawing has no pixels of its own and is made at the size of the picture */
static gboolean
thunar_preview_pane_is_drawing (ThunarPreviewPane *pane)
{
  const gchar *content_type = thunar_file_get_content_type (pane->file);

  return content_type != NULL && g_str_has_prefix (content_type, "image/svg+xml");
}



static void
thunar_preview_pane_picture_opened (GObject      *file,
                                    GAsyncResult *result,
                                    gpointer      user_data)
{
  g_autoptr (ThunarPreviewPane) pane = THUNAR_PREVIEW_PANE (user_data);
  g_autoptr (GFileInputStream) stream = NULL;
  g_autoptr (GError) error = NULL;

  stream = g_file_read_finish (G_FILE (file), result, &error);
  if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    return;

  if (stream == NULL)
    thunar_preview_pane_show_icon (pane);
  else if (thunar_preview_pane_is_drawing (pane) || MAX (pane->image_width, pane->image_height) > PICTURE_SIZE)
    gdk_pixbuf_new_from_stream_at_scale_async (G_INPUT_STREAM (stream), PICTURE_SIZE, PICTURE_SIZE, TRUE, pane->cancellable,
                                               thunar_preview_pane_pixbuf_ready, g_object_ref (pane));
  else
    gdk_pixbuf_new_from_stream_async (G_INPUT_STREAM (stream), pane->cancellable, thunar_preview_pane_pixbuf_ready, g_object_ref (pane));
}



static void
thunar_preview_pane_load_picture (ThunarPreviewPane *pane,
                                  GFile             *file)
{
  g_file_read_async (file, G_PRIORITY_DEFAULT, pane->cancellable, thunar_preview_pane_picture_opened, g_object_ref (pane));
}



static void
thunar_preview_pane_request_thumbnail (gpointer user_data)
{
  ThunarPreviewPane *pane = THUNAR_PREVIEW_PANE (user_data);

  pane->thumbnail_id = 0;
  thunar_file_request_thumbnail (pane->file, THUNAR_PREVIEW_THUMBNAIL_SIZE);
}



/* Shows the icon, which stays if no program makes thumbnails of this file */
static void
thunar_preview_pane_wait_for_thumbnail (ThunarPreviewPane *pane)
{
  thunar_preview_pane_show_icon (pane);
  g_clear_handle_id (&pane->thumbnail_id, g_source_remove);
  if (thunar_file_get_thumb_state (pane->file, THUNAR_PREVIEW_THUMBNAIL_SIZE) != THUNAR_FILE_THUMB_STATE_NONE)
    pane->thumbnail_id = g_timeout_add_once (THUMBNAIL_DELAY, thunar_preview_pane_request_thumbnail, pane);
}



static void
thunar_preview_pane_image_info_ready (GObject      *source,
                                      GAsyncResult *result,
                                      gpointer      user_data)
{
  g_autoptr (ThunarPreviewPane) pane = THUNAR_PREVIEW_PANE (user_data);
  g_autoptr (GError) error = NULL;
  gint width = 0;
  gint height = 0;

  /* without a format this is no image that can be shown; the size comes also
   * with the answer about a file which is not shown any more */
  if (gdk_pixbuf_get_file_info_finish (result, &width, &height, &error) == NULL)
    width = 0;
  if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    return;

  pane->image_width = width > 0 ? width : -1;
  pane->image_height = height;

  thunar_preview_pane_update_dimensions (pane);
  if (pane->image_needed && pane->image_width > 0)
    thunar_preview_pane_load_picture (pane, thunar_file_get_file (pane->file));
  else if (pane->image_needed)
    thunar_preview_pane_wait_for_thumbnail (pane);
}



static gboolean
thunar_preview_pane_is_image (ThunarPreviewPane *pane)
{
  const gchar *content_type = thunar_file_get_content_type (pane->file);

  return content_type != NULL && g_str_has_prefix (content_type, "image/") && thunar_file_is_regular (pane->file) && thunar_file_is_local (pane->file);
}



/* An image is its own picture, once its size is known */
static void
thunar_preview_pane_show_without_thumbnail (ThunarPreviewPane *pane)
{
  pane->image_needed = TRUE;
  if (!thunar_preview_pane_is_image (pane) || pane->image_width < 0)
    thunar_preview_pane_wait_for_thumbnail (pane);
  else if (pane->image_width > 0)
    thunar_preview_pane_load_picture (pane, thunar_file_get_file (pane->file));
}



static void
thunar_preview_pane_load_thumbnail (ThunarPreviewPane *pane)
{
  const gchar *path = thunar_file_get_thumbnail_path (pane->file, THUNAR_PREVIEW_THUMBNAIL_SIZE);
  g_autoptr (GFile) file = NULL;

  if (path == NULL)
    {
      thunar_preview_pane_show_without_thumbnail (pane);
      return;
    }

  file = g_file_new_for_path (path);
  thunar_preview_pane_load_picture (pane, file);
}



static void
thunar_preview_pane_thumbnail_updated (ThunarPreviewPane  *pane,
                                       ThunarThumbnailSize size)
{
  /* the image itself is better than its thumbnail */
  if (pane->image_needed && pane->image_width > 0)
    return;

  if (size == THUNAR_PREVIEW_THUMBNAIL_SIZE && thunar_file_get_thumb_state (pane->file, size) == THUNAR_FILE_THUMB_STATE_READY)
    thunar_preview_pane_load_thumbnail (pane);
}



/* The beginning of a file as text for the screen, or NULL if it is not text */
static gchar *
thunar_preview_pane_decode_text (GBytes *bytes)
{
  gsize        size;
  const gchar *data = g_bytes_get_data (bytes, &size);
  const gchar *end;

  if (size == 0 || memchr (data, '\0', size) != NULL)
    return NULL;

  /* the last character can be cut where the reading ended */
  if (g_utf8_validate_len (data, size, &end) || (size == TEXT_BYTES && data + size - end < 4))
    return g_strndup (data, end - data);

  return g_convert (data, size, "UTF-8", "ISO-8859-1", NULL, NULL, NULL);
}



static void
thunar_preview_pane_text_ready (GObject      *stream,
                                GAsyncResult *result,
                                gpointer      user_data)
{
  g_autoptr (ThunarPreviewPane) pane = THUNAR_PREVIEW_PANE (user_data);
  g_autoptr (GBytes) bytes = NULL;
  g_autoptr (GError) error = NULL;
  gchar *text;

  bytes = g_input_stream_read_bytes_finish (G_INPUT_STREAM (stream), result, &error);
  if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    return;

  text = bytes != NULL ? thunar_preview_pane_decode_text (bytes) : NULL;
  if (text != NULL)
    thunar_preview_pane_set_picture (pane, NULL, text);
  else
    thunar_preview_pane_show_icon (pane);
}



static void
thunar_preview_pane_text_opened (GObject      *file,
                                 GAsyncResult *result,
                                 gpointer      user_data)
{
  g_autoptr (ThunarPreviewPane) pane = THUNAR_PREVIEW_PANE (user_data);
  g_autoptr (GFileInputStream) stream = NULL;
  g_autoptr (GError) error = NULL;

  stream = g_file_read_finish (G_FILE (file), result, &error);
  if (g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
    return;

  if (stream != NULL)
    g_input_stream_read_bytes_async (G_INPUT_STREAM (stream), TEXT_BYTES, G_PRIORITY_DEFAULT, pane->cancellable,
                                     thunar_preview_pane_text_ready, g_object_ref (pane));
  else
    thunar_preview_pane_show_icon (pane);
}



static void
thunar_preview_pane_show_icon (ThunarPreviewPane *pane)
{
  g_autoptr (ThunarIconFactory) factory = thunar_icon_factory_get_default ();
  g_autoptr (GdkPixbuf) icon = NULL;
  gint scale_factor = gtk_widget_get_scale_factor (pane->picture);

  if (pane->file != NULL)
    icon = thunar_icon_factory_load_file_icon (factory, pane->file, THUNAR_FILE_ICON_STATE_DEFAULT, ICON_SIZE, scale_factor, FALSE,
                                               gtk_widget_get_style_context (pane->picture));
  else
    icon = thunar_icon_factory_load_icon (factory, "fileviewer-multiple", ICON_SIZE, scale_factor, FALSE, FALSE, NULL);

  if (icon != NULL)
    thunar_preview_pane_set_pixbuf (pane, icon);
  else
    thunar_preview_pane_set_picture (pane, NULL, NULL);
}



/* Looks for a picture of the file. The one before stays until this one is
 * there, unless it takes the time of making a thumbnail. */
static void
thunar_preview_pane_load (ThunarPreviewPane *pane)
{
  const gchar *content_type = thunar_file_get_content_type (pane->file);
  gboolean     is_image = thunar_preview_pane_is_image (pane);

  thunar_preview_pane_stop (pane);
  pane->cancellable = g_cancellable_new ();
  pane->content_date = thunar_file_get_date (pane->file, THUNAR_FILE_DATE_MODIFIED);
  pane->content_size = thunar_file_get_size (pane->file);
  pane->image_width = pane->image_height = 0;
  pane->image_needed = FALSE;

  if (is_image)
    {
      g_autofree gchar *path = g_file_get_path (thunar_file_get_file (pane->file));
      gdk_pixbuf_get_file_info_async (path, pane->cancellable, thunar_preview_pane_image_info_ready, g_object_ref (pane));
    }

  if (!thunar_file_is_regular (pane->file))
    {
      thunar_preview_pane_show_icon (pane);
    }
  else if (!is_image && thunar_file_is_local (pane->file) && content_type != NULL && g_content_type_is_a (content_type, "text/plain"))
    {
      g_file_read_async (thunar_file_get_file (pane->file), G_PRIORITY_DEFAULT, pane->cancellable, thunar_preview_pane_text_opened, g_object_ref (pane));
    }
  else
    {
      if (thunar_file_get_thumb_state (pane->file, THUNAR_PREVIEW_THUMBNAIL_SIZE) == THUNAR_FILE_THUMB_STATE_READY
          && !(is_image && thunar_preview_pane_is_drawing (pane)))
        thunar_preview_pane_load_thumbnail (pane);
      else
        thunar_preview_pane_show_without_thumbnail (pane);
    }
}



static void
thunar_preview_pane_file_changed (ThunarPreviewPane *pane)
{
  thunar_preview_pane_update_details (pane);

  if (pane->content_date != thunar_file_get_date (pane->file, THUNAR_FILE_DATE_MODIFIED)
      || pane->content_size != thunar_file_get_size (pane->file))
    thunar_preview_pane_load (pane);
}



/* The program goes on to another selection, which comes on its own */
static void
thunar_preview_pane_file_destroyed (ThunarPreviewPane *pane)
{
  thunar_preview_pane_set_files (pane, NULL);
}



static void
thunar_preview_pane_file_counted (ThunarPreviewPane *pane)
{
  gint              n_files = thunar_file_get_file_count (pane->file, NULL, NULL);
  g_autofree gchar *text = NULL;

  thunar_preview_pane_stop_count (pane);
  text = g_strdup_printf (ngettext ("%u item", "%u items", n_files), n_files);
  thunar_preview_pane_set_row (pane, ROW_CONTENTS, text);
}



static const gchar *
thunar_preview_pane_get_extension (ThunarFile *file)
{
  const gchar *name = thunar_file_get_basename (file);
  const gchar *dot = strrchr (name, '.');

  /* the dot of a hidden file begins its name */
  return dot != NULL && dot != name && !thunar_file_is_directory (file) ? dot + 1 : NULL;
}



static void
thunar_preview_pane_update_general (ThunarPreviewPane *pane,
                                    gboolean           binary_sizes)
{
  static const struct
  {
    PreviewRow         row;
    ThunarFileDateType type;
  } dates[] = {
    { ROW_MODIFIED, THUNAR_FILE_DATE_MODIFIED },
    { ROW_CREATED, THUNAR_FILE_DATE_CREATED },
    { ROW_ACCESSED, THUNAR_FILE_DATE_ACCESSED },
  };

  g_autofree gchar *path = g_file_get_parse_name (thunar_file_get_file (pane->file));
  g_autofree gchar *size = NULL;
  g_autofree gchar *deleted = NULL;
  g_autofree gchar *date_custom_style = NULL;
  ThunarDateStyle   date_style;

  g_object_get (pane->preferences, "misc-date-style", &date_style, "misc-date-custom-style", &date_custom_style, NULL);

  /* the short date of the lists leaves out the hour */
  if (date_style == THUNAR_DATE_STYLE_SIMPLE)
    date_style = THUNAR_DATE_STYLE_LONG;

  if (!thunar_file_is_directory (pane->file))
    size = thunar_file_get_size_string_long (pane->file, binary_sizes);
  if (thunar_file_is_trashed (pane->file))
    deleted = thunar_file_get_deletion_date (pane->file, date_style, date_custom_style);

  thunar_preview_pane_set_row (pane, ROW_PATH, path);
  thunar_preview_pane_set_row (pane, ROW_SIZE, size);
  thunar_preview_pane_set_row (pane, ROW_TYPE, thunar_file_get_content_type (pane->file));
  thunar_preview_pane_set_row (pane, ROW_LINK_TARGET, thunar_file_is_symlink (pane->file) ? thunar_file_get_symlink_target (pane->file) : NULL);
  thunar_preview_pane_set_row (pane, ROW_ORIGINAL_PATH, thunar_file_get_original_path (pane->file));
  thunar_preview_pane_set_row (pane, ROW_DELETED, deleted);
  thunar_preview_pane_set_row (pane, ROW_EXTENSION, thunar_preview_pane_get_extension (pane->file));

  for (guint n = 0; n < G_N_ELEMENTS (dates); ++n)
    {
      g_autofree gchar *date = thunar_file_get_date_string (pane->file, dates[n].type, date_style, date_custom_style);
      thunar_preview_pane_set_row (pane, dates[n].row, thunar_file_get_date (pane->file, dates[n].type) > 0 ? date : NULL);
    }

  /* a remote folder would be asked over the network at every selection */
  thunar_preview_pane_stop_count (pane);
  if (thunar_file_is_directory (pane->file) && thunar_file_is_local (pane->file) && thunar_file_is_readable (pane->file))
    {
      pane->count_job = thunar_io_jobs_count_files (pane->file);
      g_signal_connect_swapped (pane->count_job, "finished", G_CALLBACK (thunar_preview_pane_file_counted), pane);
      thunar_job_launch (pane->count_job);
    }
  else
    {
      thunar_preview_pane_set_row (pane, ROW_CONTENTS, NULL);
    }

  thunar_preview_pane_update_dimensions (pane);
}



static void
thunar_preview_pane_update_groups (ThunarPreviewPane *pane,
                                   gboolean           changeable)
{
  GtkComboBoxText *combo = GTK_COMBO_BOX_TEXT (pane->group_combo);
  g_autoptr (ThunarUser) user = thunar_file_get_user (pane->file);
  g_autoptr (ThunarGroup) group = thunar_file_get_group (pane->file);
  g_autofree gchar *active = group != NULL ? g_strdup_printf ("%u", thunar_group_get_id (group)) : NULL;

  gtk_combo_box_text_remove_all (combo);
  if (group != NULL)
    gtk_combo_box_text_append (combo, active, thunar_group_get_name (group));

  /* the owner can give a file to any group that the owner is in */
  if (user != NULL && changeable)
    for (GList *lp = thunar_user_get_groups (user); lp != NULL; lp = lp->next)
      if (lp->data != group)
        {
          g_autofree gchar *id = g_strdup_printf ("%u", thunar_group_get_id (lp->data));
          gtk_combo_box_text_append (combo, id, thunar_group_get_name (lp->data));
        }

  gtk_combo_box_set_active_id (GTK_COMBO_BOX (combo), active);
  gtk_widget_set_sensitive (pane->group_combo, changeable);
}



static void
thunar_preview_pane_update_permissions (ThunarPreviewPane *pane)
{
  ThunarFileMode mode = thunar_file_get_mode (pane->file);
  gboolean       changeable = thunar_file_is_chmodable (pane->file);
  g_autoptr (ThunarUser) user = thunar_file_get_user (pane->file);
  g_autofree gchar *mode_text = thunar_file_get_mode_string (pane->file);
  g_autofree gchar *octal = g_strdup_printf ((mode & 07000) != 0 ? "%04o" : "%03o", mode & 07777);
  g_autofree gchar *owner = NULL;

  pane->updating = TRUE;

  for (guint n = 0; n < N_MODE_BITS; ++n)
    {
      gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (pane->mode_buttons[n]), (mode & (0400 >> n)) != 0);
      gtk_widget_set_sensitive (pane->mode_buttons[n], changeable);
    }

  /* without the type of the file, which is told above */
  gtk_label_set_text (GTK_LABEL (pane->mode_label), mode_text + 1);
  gtk_entry_set_text (GTK_ENTRY (pane->octal_entry), octal);
  gtk_widget_set_sensitive (pane->octal_entry, changeable);

  if (user == NULL)
    owner = g_strdup (_("Unknown file owner"));
  else if (thunar_user_get_real_name (user) != NULL)
    owner = g_strdup_printf ("%s (%s)", thunar_user_get_real_name (user), thunar_user_get_name (user));
  else
    owner = g_strdup (thunar_user_get_name (user));
  gtk_label_set_text (GTK_LABEL (pane->owner_label), owner);

  thunar_preview_pane_update_groups (pane, changeable);

  pane->updating = FALSE;
}



static void
thunar_preview_pane_update_details (ThunarPreviewPane *pane)
{
  g_autofree gchar *kind = thunar_file_get_content_type_desc (pane->file, FALSE);
  g_autofree gchar *size = NULL;
  g_autofree gchar *summary = NULL;
  g_autofree gchar *picture_name = NULL;
  gboolean          binary_sizes;

  g_object_get (pane->preferences, "misc-file-size-binary", &binary_sizes, NULL);

  if (!thunar_file_is_directory (pane->file))
    size = thunar_file_get_size_string_formatted (pane->file, binary_sizes);
  if (kind != NULL && size != NULL)
    summary = g_strdup_printf ("%s - %s", kind, size);

  gtk_label_set_text (GTK_LABEL (pane->name_label), thunar_file_get_display_name (pane->file));
  gtk_widget_set_tooltip_text (pane->name_label, thunar_file_get_display_name (pane->file));
  gtk_label_set_text (GTK_LABEL (pane->summary_label), summary != NULL ? summary : kind);

  picture_name = g_strdup_printf (_("Preview of %s"), thunar_file_get_display_name (pane->file));
  atk_object_set_name (gtk_widget_get_accessible (pane->picture), picture_name);

  if (pane->general != NULL)
    {
      thunar_preview_pane_update_general (pane, binary_sizes);
      gtk_widget_show (pane->general);

      /* a file system without owners has no permissions to show */
      gtk_widget_set_visible (pane->permissions, thunar_file_get_mode (pane->file) != 0 || thunar_file_is_chmodable (pane->file));
      if (pane->job == NULL)
        thunar_preview_pane_update_permissions (pane);
    }
}



static void
thunar_preview_pane_show_several (ThunarPreviewPane *pane,
                                  GList             *files)
{
  g_autofree gchar *name = NULL;
  g_autofree gchar *size = NULL;
  guint64           total = 0;
  guint             n_files = 0;
  guint             n_sized = 0;
  gboolean          binary_sizes;

  for (GList *lp = files; lp != NULL; lp = lp->next, ++n_files)
    if (!thunar_file_is_directory (lp->data))
      {
        total += thunar_file_get_size (lp->data);
        ++n_sized;
      }

  g_object_get (pane->preferences, "misc-file-size-binary", &binary_sizes, NULL);
  name = g_strdup_printf (ngettext ("%u item", "%u items", n_files), n_files);
  if (n_sized > 0)
    size = g_format_size_full (total, binary_sizes ? G_FORMAT_SIZE_IEC_UNITS : G_FORMAT_SIZE_DEFAULT);

  gtk_label_set_text (GTK_LABEL (pane->name_label), n_files > 0 ? name : "");
  gtk_widget_set_tooltip_text (pane->name_label, NULL);
  gtk_label_set_text (GTK_LABEL (pane->summary_label), size != NULL ? size : "");
  atk_object_set_name (gtk_widget_get_accessible (pane->picture), n_files > 0 ? name : "");
  if (pane->general != NULL)
    {
      gtk_widget_hide (pane->general);
      gtk_widget_hide (pane->permissions);
    }

  if (n_files > 0)
    thunar_preview_pane_show_icon (pane);
  else
    thunar_preview_pane_set_picture (pane, NULL, NULL);
}



/**
 * thunar_preview_pane_set_files:
 * @pane  : a #ThunarPreviewPane.
 * @files : (nullable): the #ThunarFile<!---->s to show.
 *
 * Shows one file with its picture and properties, or how many files there are.
 **/
void
thunar_preview_pane_set_files (ThunarPreviewPane *pane,
                               GList             *files)
{
  ThunarFile *file = files != NULL && files->next == NULL ? files->data : NULL;

  _thunar_return_if_fail (THUNAR_IS_PREVIEW_PANE (pane));

  if (file != NULL && file == pane->file)
    return;

  thunar_preview_pane_stop (pane);
  thunar_preview_pane_stop_count (pane);
  if (pane->file != NULL)
    {
      g_signal_handlers_disconnect_by_data (pane->file, pane);
      g_clear_object (&pane->file);
    }

  if (file == NULL)
    {
      thunar_preview_pane_show_several (pane, files);
      return;
    }

  pane->file = g_object_ref (file);
  g_signal_connect_swapped (file, "changed", G_CALLBACK (thunar_preview_pane_file_changed), pane);
  g_signal_connect_swapped (file, "destroy", G_CALLBACK (thunar_preview_pane_file_destroyed), pane);
  g_signal_connect_swapped (file, "thumbnail-updated", G_CALLBACK (thunar_preview_pane_thumbnail_updated), pane);

  /* the number of files of another folder is no answer, not even for a moment */
  if (pane->general != NULL)
    thunar_preview_pane_set_row (pane, ROW_CONTENTS, "…");
  thunar_preview_pane_load (pane);
  thunar_preview_pane_update_details (pane);
}



static ThunarJobResponse
thunar_preview_pane_job_ask (ThunarPreviewPane *pane,
                             const gchar       *message,
                             ThunarJobResponse  choices)
{
  return thunar_dialogs_show_job_ask (GTK_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (pane))), message, choices);
}



static void
thunar_preview_pane_job_error (ThunarPreviewPane *pane,
                               GError            *error)
{
  thunar_dialogs_show_error (gtk_widget_get_toplevel (GTK_WIDGET (pane)), error, _("Error while changing file permissions"));
}



static void
thunar_preview_pane_forget_job (ThunarPreviewPane *pane)
{
  if (pane->job != NULL)
    g_signal_handlers_disconnect_by_data (pane->job, pane);
  g_clear_object (&pane->job);
  g_clear_object (&pane->job_file);
}



static void
thunar_preview_pane_job_finished (ThunarPreviewPane *pane)
{
  g_autoptr (ThunarFile) file = g_object_ref (pane->job_file);
  GtkWidget *window = gtk_widget_get_toplevel (GTK_WIDGET (pane));

  thunar_preview_pane_forget_job (pane);
  gtk_widget_set_sensitive (pane->permissions_grid, TRUE);
  if (pane->job_control != NULL && GTK_IS_WINDOW (window) && gtk_window_get_focus (GTK_WINDOW (window)) == NULL)
    gtk_widget_grab_focus (pane->job_control);

  /* shows what the file has by now, also after an error */
  thunar_file_reload (file);
  if (pane->file != NULL)
    thunar_preview_pane_update_permissions (pane);
}



/* The file whose permissions are shown: the target of a link, which has none of its own */
static GList *
thunar_preview_pane_get_job_files (ThunarPreviewPane *pane)
{
  GFile *file = thunar_file_get_file (pane->file);
  GFile *target = thunar_g_file_resolve_symlink (file);

  return g_list_append (NULL, target != NULL ? target : g_object_ref (file));
}



static void
thunar_preview_pane_start_job (ThunarPreviewPane *pane,
                               ThunarJob         *job)
{
  pane->job = job;
  pane->job_file = g_object_ref (pane->file);
  pane->job_control = gtk_container_get_focus_child (GTK_CONTAINER (pane->permissions_grid));
  gtk_widget_set_sensitive (pane->permissions_grid, FALSE);

  g_signal_connect_swapped (job, "ask", G_CALLBACK (thunar_preview_pane_job_ask), pane);
  g_signal_connect_swapped (job, "error", G_CALLBACK (thunar_preview_pane_job_error), pane);
  g_signal_connect_swapped (job, "finished", G_CALLBACK (thunar_preview_pane_job_finished), pane);
  thunar_job_launch (job);
}



static void
thunar_preview_pane_change_mode (ThunarPreviewPane *pane,
                                 ThunarFileMode     mask,
                                 ThunarFileMode     mode)
{
  g_autolist (GFile) files = thunar_preview_pane_get_job_files (pane);

  thunar_preview_pane_start_job (pane, thunar_io_jobs_change_mode (files, mask, mode, mask, mode, FALSE));
}



static void
thunar_preview_pane_mode_toggled (ThunarPreviewPane *pane,
                                  GtkToggleButton   *button)
{
  ThunarFileMode bit;

  if (pane->updating || pane->file == NULL)
    return;

  bit = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (button), "mode-bit"));
  thunar_preview_pane_change_mode (pane, bit, gtk_toggle_button_get_active (button) ? bit : 0);
}



static void
thunar_preview_pane_octal_activated (ThunarPreviewPane *pane)
{
  const gchar *text = gtk_entry_get_text (GTK_ENTRY (pane->octal_entry));
  gsize        length = strlen (text);

  if (pane->file == NULL)
    return;

  if (length < 3 || length > 4 || strspn (text, "01234567") != length)
    {
      gtk_widget_error_bell (pane->octal_entry);
      thunar_preview_pane_update_permissions (pane);
      return;
    }

  thunar_preview_pane_change_mode (pane, 07777, g_ascii_strtoull (text, NULL, 8));
}



/* What was typed and not confirmed is not what the file has */
static gboolean
thunar_preview_pane_octal_left (ThunarPreviewPane *pane)
{
  if (pane->file != NULL && pane->job == NULL)
    thunar_preview_pane_update_permissions (pane);
  return GDK_EVENT_PROPAGATE;
}



static void
thunar_preview_pane_group_changed (ThunarPreviewPane *pane)
{
  const gchar *id = gtk_combo_box_get_active_id (GTK_COMBO_BOX (pane->group_combo));
  g_autolist (GFile) files = NULL;

  if (pane->updating || pane->file == NULL || id == NULL)
    return;

  files = thunar_preview_pane_get_job_files (pane);
  thunar_preview_pane_start_job (pane, thunar_io_jobs_change_group (files, g_ascii_strtoull (id, NULL, 10), FALSE));
}



static void
thunar_preview_pane_dispose (GObject *object)
{
  ThunarPreviewPane *pane = THUNAR_PREVIEW_PANE (object);

  thunar_preview_pane_stop (pane);
  thunar_preview_pane_stop_count (pane);
  thunar_preview_pane_forget_job (pane);
  if (pane->file != NULL)
    {
      g_signal_handlers_disconnect_by_data (pane->file, pane);
      g_clear_object (&pane->file);
    }

  (*G_OBJECT_CLASS (thunar_preview_pane_parent_class)->dispose) (object);
}



static void
thunar_preview_pane_finalize (GObject *object)
{
  ThunarPreviewPane *pane = THUNAR_PREVIEW_PANE (object);

  g_clear_pointer (&pane->surface, cairo_surface_destroy);
  g_free (pane->text);
  g_object_unref (pane->preferences);

  (*G_OBJECT_CLASS (thunar_preview_pane_parent_class)->finalize) (object);
}



/* A scrolled window has its scroll bars, which its accessible object needs, only by now */
static void
thunar_preview_pane_constructed (GObject *object)
{
  ThunarPreviewPane *pane = THUNAR_PREVIEW_PANE (object);
  AtkObject         *picture;
  GtkWidget         *box;

  (*G_OBJECT_CLASS (thunar_preview_pane_parent_class)->constructed) (object);

  pane->preferences = thunar_preferences_get ();
  g_object_bind_property (pane->preferences, "misc-support-overlay-scrolling", pane, "overlay-scrolling", G_BINDING_SYNC_CREATE);

  gtk_style_context_add_class (gtk_widget_get_style_context (GTK_WIDGET (pane)), "preview-pane");
  atk_object_set_name (gtk_widget_get_accessible (GTK_WIDGET (pane)), _("Preview"));

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add (GTK_CONTAINER (pane), box);

  pane->picture = gtk_drawing_area_new ();
  picture = gtk_widget_get_accessible (pane->picture);
  atk_object_set_role (picture, ATK_ROLE_IMAGE);
  gtk_widget_set_size_request (pane->picture, -1, PICTURE_HEIGHT);
  g_signal_connect (pane->picture, "draw", G_CALLBACK (thunar_preview_pane_draw_picture), pane);
  gtk_box_pack_start (GTK_BOX (box), pane->picture, FALSE, FALSE, 0);

  pane->name_label = g_object_new (GTK_TYPE_LABEL, "wrap", TRUE, "wrap-mode", PANGO_WRAP_WORD_CHAR, "lines", 3, "ellipsize", PANGO_ELLIPSIZE_END,
                                   "max-width-chars", 1, "justify", GTK_JUSTIFY_CENTER, "margin-start", 8, "margin-end", 8, NULL);
  gtk_label_set_attributes (GTK_LABEL (pane->name_label), thunar_pango_attr_list_bold ());
  gtk_box_pack_start (GTK_BOX (box), pane->name_label, FALSE, FALSE, 0);

  pane->summary_label = g_object_new (GTK_TYPE_LABEL, "wrap", TRUE, "max-width-chars", 1, "justify", GTK_JUSTIFY_CENTER,
                                      "margin-start", 8, "margin-end", 8, "margin-bottom", 8, NULL);
  gtk_style_context_add_class (gtk_widget_get_style_context (pane->summary_label), "dim-label");
  gtk_box_pack_start (GTK_BOX (box), pane->summary_label, FALSE, FALSE, 0);

  gtk_widget_show_all (box);
}



static void
thunar_preview_pane_class_init (ThunarPreviewPaneClass *klass)
{
  G_OBJECT_CLASS (klass)->constructed = thunar_preview_pane_constructed;
  G_OBJECT_CLASS (klass)->dispose = thunar_preview_pane_dispose;
  G_OBJECT_CLASS (klass)->finalize = thunar_preview_pane_finalize;
}



static void
thunar_preview_pane_init (ThunarPreviewPane *pane)
{
}



/* A section that can be folded, with a grid for its contents */
static GtkWidget *
thunar_preview_pane_add_section (ThunarPreviewPane *pane,
                                 const gchar       *title,
                                 GtkWidget        **section)
{
  GtkWidget *box = gtk_bin_get_child (GTK_BIN (gtk_bin_get_child (GTK_BIN (pane))));
  GtkWidget *grid = gtk_grid_new ();

  gtk_grid_set_column_spacing (GTK_GRID (grid), 8);
  gtk_grid_set_row_spacing (GTK_GRID (grid), 4);
  g_object_set (grid, "margin-start", 8, "margin-end", 8, "margin-top", 4, "margin-bottom", 8, NULL);
  gtk_widget_show (grid);

  *section = gtk_expander_new (title);
  gtk_expander_set_expanded (GTK_EXPANDER (*section), TRUE);
  gtk_label_set_attributes (GTK_LABEL (gtk_expander_get_label_widget (GTK_EXPANDER (*section))), thunar_pango_attr_list_bold ());
  gtk_container_add (GTK_CONTAINER (*section), grid);
  gtk_box_pack_start (GTK_BOX (box), *section, FALSE, FALSE, 0);

  return grid;
}



static GtkWidget *
thunar_preview_pane_attach_label (GtkWidget   *grid,
                                  const gchar *text,
                                  gint         row,
                                  GtkWidget   *value)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_label_set_xalign (GTK_LABEL (label), 0.0f);
  gtk_label_set_yalign (GTK_LABEL (label), 0.0f);
  gtk_style_context_add_class (gtk_widget_get_style_context (label), "dim-label");
  gtk_grid_attach (GTK_GRID (grid), label, 0, row, 1, 1);
  gtk_widget_show (label);
  if (value != NULL)
    thunar_gtk_label_set_a11y_relation (GTK_LABEL (label), value);
  return label;
}



/* A text that can be selected and copied with the pointer, and is no stop of the Tab key */
static GtkWidget *
thunar_preview_pane_new_value (void)
{
  return g_object_new (GTK_TYPE_LABEL, "xalign", 0.0f, "wrap", TRUE, "wrap-mode", PANGO_WRAP_WORD_CHAR, "lines", 4, "ellipsize", PANGO_ELLIPSIZE_END,
                       "max-width-chars", 1, "hexpand", TRUE, "selectable", TRUE, "can-focus", FALSE, "visible", TRUE, NULL);
}



static void
thunar_preview_pane_add_details (ThunarPreviewPane *pane)
{
  GtkWidget *grid = thunar_preview_pane_add_section (pane, _("General"), &pane->general);
  GtkWidget *filler;
  gint       row = 0;

  for (guint n = 0; n < N_ROWS; ++n)
    {
      pane->row_values[n] = thunar_preview_pane_new_value ();
      gtk_grid_attach (GTK_GRID (grid), pane->row_values[n], 1, n, 1, 1);
      pane->row_labels[n] = thunar_preview_pane_attach_label (grid, _(row_names[n]), n, pane->row_values[n]);
    }

  grid = thunar_preview_pane_add_section (pane, _("Permissions"), &pane->permissions);
  pane->permissions_grid = grid;

  for (guint n = 0; n < G_N_ELEMENTS (access_letters); ++n)
    {
      GtkWidget *label = gtk_label_new (access_letters[n]);

      gtk_widget_set_tooltip_text (label, _(access_names[n]));
      gtk_widget_set_size_request (label, 28, -1);
      gtk_grid_attach (GTK_GRID (grid), label, n + 1, row, 1, 1);
      gtk_widget_show (label);
    }

  /* takes the width that is left over, to keep the marks together */
  filler = gtk_label_new (NULL);
  gtk_widget_set_hexpand (filler, TRUE);
  gtk_grid_attach (GTK_GRID (grid), filler, G_N_ELEMENTS (access_letters) + 1, row, 1, 1);
  gtk_widget_show (filler);

  for (guint n = 0; n < N_MODE_BITS; ++n)
    {
      guint             n_class = n / G_N_ELEMENTS (access_names);
      guint             n_access = n % G_N_ELEMENTS (access_names);
      GtkWidget        *button = gtk_check_button_new ();
      g_autofree gchar *name = g_strdup_printf ("%s: %s", _(class_names[n_class]), _(access_names[n_access]));

      if (n_access == 0)
        thunar_preview_pane_attach_label (grid, _(class_names[n_class]), ++row, NULL);

      atk_object_set_name (gtk_widget_get_accessible (button), name);
      gtk_widget_set_tooltip_text (button, name);
      gtk_widget_set_halign (button, GTK_ALIGN_CENTER);
      g_object_set_data (G_OBJECT (button), "mode-bit", GUINT_TO_POINTER (0400 >> n));
      g_signal_connect_swapped (button, "toggled", G_CALLBACK (thunar_preview_pane_mode_toggled), pane);
      gtk_grid_attach (GTK_GRID (grid), button, n_access + 1, row, 1, 1);
      gtk_widget_show (button);
      pane->mode_buttons[n] = button;
    }

  pane->octal_entry = gtk_entry_new ();
  gtk_entry_set_max_length (GTK_ENTRY (pane->octal_entry), 4);
  gtk_entry_set_width_chars (GTK_ENTRY (pane->octal_entry), 5);
  gtk_entry_set_max_width_chars (GTK_ENTRY (pane->octal_entry), 5);
  gtk_entry_set_input_purpose (GTK_ENTRY (pane->octal_entry), GTK_INPUT_PURPOSE_DIGITS);
  gtk_widget_set_tooltip_text (pane->octal_entry, _("Type the permissions as a number and press Enter"));
  g_signal_connect_swapped (pane->octal_entry, "activate", G_CALLBACK (thunar_preview_pane_octal_activated), pane);
  g_signal_connect_swapped (pane->octal_entry, "focus-out-event", G_CALLBACK (thunar_preview_pane_octal_left), pane);
  gtk_grid_attach (GTK_GRID (grid), pane->octal_entry, 1, ++row, 2, 1);
  gtk_widget_show (pane->octal_entry);
  gtk_widget_set_valign (thunar_preview_pane_attach_label (grid, _("Octal"), row, pane->octal_entry), GTK_ALIGN_CENTER);

  pane->mode_label = gtk_label_new (NULL);
  gtk_style_context_add_class (gtk_widget_get_style_context (pane->mode_label), "monospace");
  gtk_label_set_xalign (GTK_LABEL (pane->mode_label), 0.0f);
  gtk_grid_attach (GTK_GRID (grid), pane->mode_label, 3, row, 2, 1);
  gtk_widget_show (pane->mode_label);

  pane->owner_label = thunar_preview_pane_new_value ();
  gtk_grid_attach (GTK_GRID (grid), pane->owner_label, 1, ++row, 4, 1);
  thunar_preview_pane_attach_label (grid, _("Owner"), row, pane->owner_label);

  pane->group_combo = gtk_combo_box_text_new ();
  g_signal_connect_swapped (pane->group_combo, "changed", G_CALLBACK (thunar_preview_pane_group_changed), pane);
  gtk_grid_attach (GTK_GRID (grid), pane->group_combo, 1, ++row, 4, 1);
  gtk_widget_show (pane->group_combo);
  gtk_widget_set_valign (thunar_preview_pane_attach_label (grid, _("Group"), row, pane->group_combo), GTK_ALIGN_CENTER);
}



/**
 * thunar_preview_pane_new:
 * @with_details : whether the properties of the file are below its name.
 **/
GtkWidget *
thunar_preview_pane_new (gboolean with_details)
{
  ThunarPreviewPane *pane = g_object_new (THUNAR_TYPE_PREVIEW_PANE,
                                          "hscrollbar-policy", GTK_POLICY_NEVER,
                                          "vscrollbar-policy", with_details ? GTK_POLICY_AUTOMATIC : GTK_POLICY_NEVER, NULL);

  if (with_details)
    {
      gtk_widget_set_size_request (GTK_WIDGET (pane), PANE_WIDTH, -1);
      thunar_preview_pane_add_details (pane);
    }
  return GTK_WIDGET (pane);
}
