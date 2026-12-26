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


#ifndef __THUNAR_DEFAULT_HANDLER_H__
#define __THUNAR_DEFAULT_HANDLER_H__

#include <glib.h>

G_BEGIN_DECLS;

/* Whether this program opens the folders of the current desktop. The choice
 * lives in the mimeapps.list of that desktop alone, other desktops of the same
 * account keep theirs. */

gboolean
thunar_default_handler_is_supported (void);
gboolean
thunar_default_handler_get_active (void);
gboolean
thunar_default_handler_set_active (gboolean active,
                                   GError **error);

G_END_DECLS;

#endif /* !__THUNAR_DEFAULT_HANDLER_H__ */
