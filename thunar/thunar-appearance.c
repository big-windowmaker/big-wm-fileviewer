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


/* The look of the File Viewer: a stylesheet of the application, in the light
 * or the dark grays, whichever goes with the theme of the desktop. */

#include "thunar/thunar-appearance.h"

#define RESOURCES "/org/xfce/thunar/"

static void
thunar_appearance_update (GtkCssProvider *provider,
                          GParamSpec     *pspec,
                          GtkSettings    *settings)
{
  g_autoptr (GtkStyleContext) context = gtk_style_context_new ();
  g_autofree gchar           *theme_name = NULL;
  GdkRGBA                     color;
  gboolean                    dark;

  /* these themes are chosen for their own colors */
  g_object_get (settings, "gtk-theme-name", &theme_name, NULL);
  if (theme_name != NULL && g_str_has_prefix (theme_name, "HighContrast"))
    {
      gtk_css_provider_load_from_data (provider, "", 0, NULL);
      return;
    }

  dark = gtk_style_context_lookup_color (context, "theme_bg_color", &color)
         && 0.299 * color.red + 0.587 * color.green + 0.114 * color.blue < 0.5;
  gtk_css_provider_load_from_resource (provider, dark ? RESOURCES "style/dark.css" : RESOURCES "style/light.css");
}



void
thunar_appearance_init (void)
{
  g_autoptr (GtkCssProvider) provider = gtk_css_provider_new ();
  GtkSettings               *settings = gtk_settings_get_default ();

  /* the File Viewer has no fades or gliding scrolls: each redraws a window for
   * a fifth of a second after a click */
  g_object_set (settings, "gtk-enable-animations", FALSE, NULL);

  gtk_icon_theme_add_resource_path (gtk_icon_theme_get_default (), RESOURCES "icons");
  gtk_style_context_add_provider_for_screen (gdk_screen_get_default (), GTK_STYLE_PROVIDER (provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  g_signal_connect_object (settings, "notify::gtk-theme-name", G_CALLBACK (thunar_appearance_update), provider, G_CONNECT_SWAPPED);
  g_signal_connect_object (settings, "notify::gtk-application-prefer-dark-theme", G_CALLBACK (thunar_appearance_update), provider, G_CONNECT_SWAPPED);
  thunar_appearance_update (provider, NULL, settings);
}
