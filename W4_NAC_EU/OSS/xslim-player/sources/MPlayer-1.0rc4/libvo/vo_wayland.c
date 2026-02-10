/*
 * video driver for Wayland
 *
 * MPlayer is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * MPlayer is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with MPlayer; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include <wayland-client.h>
#include <wayland-ivi/wayland-ivi-client-protocol.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <poll.h>

#include "config.h"
#include "video_out.h"
#include "video_out_internal.h"
#include "fastmemcpy.h"
#include <errno.h>
#include <fcntl.h>

static const vo_info_t info = {
	"Wayland Output",
	"wayland",
	"XS Embedded GmbH",
	""
};

const LIBVO_EXTERN(wayland)

typedef struct
{
	struct wl_display* display;
	struct wl_compositor* compositor;
    struct wl_registry *registry;
	struct wl_shm* shm;
	struct wl_seat* seat;
	struct wl_shell* shell;
	struct wl_ivi* ivi;
	struct wl_surface* focused_surface;
	struct wl_pointer* pointer;
} wayland_globals_t;

typedef struct
{
	int width;
	int height;
	int stride;
	int shm_fd;
	uint8_t* data;
	struct wl_buffer* buffer;
} buffer_t;

static wayland_globals_t wl;
static buffer_t* buffer;
static struct wl_surface* surface;
static int wayland_fd = -1;

static void window_handle_motion(void *data, struct wl_pointer *wl_pointer, uint32_t time, wl_fixed_t surface_x, wl_fixed_t surface_y)
{
}

static void window_handle_button(void *data, struct wl_pointer *pointer, uint32_t serial, uint32_t time, uint32_t button, uint32_t state)
{
	wayland_globals_t* wl = (wayland_globals_t*)data;
	struct wl_shell_surface *shell_surface = wl_surface_get_user_data(wl->focused_surface);
	if (state && shell_surface)
	{
		wl_shell_surface_move(shell_surface, wl->seat, time);
	}
}

static void window_handle_enter(void *data, struct wl_pointer *wl_pointer, uint32_t serial, struct wl_surface *surface, wl_fixed_t surface_x, wl_fixed_t surface_y)
{
   wayland_globals_t* wl = (wayland_globals_t*)data;
   wl->focused_surface = surface;
}

static void window_handle_leave(void *data, struct wl_pointer *wl_pointer, uint32_t serial, struct wl_surface *surface)
{
   wayland_globals_t* wl = (wayland_globals_t*)data;
   wl->focused_surface = NULL;
}

static void window_handle_axis(void *data, struct wl_pointer *wl_pointer, uint32_t time, uint32_t axis, wl_fixed_t value)
{
}

static const struct wl_pointer_listener pointer_listener =
{
   window_handle_enter,
   window_handle_leave,
   window_handle_motion,
   window_handle_button,
   window_handle_axis
};

static
void seat_capabilities(void *data, struct wl_seat *seat, uint32_t caps)
{
   wayland_globals_t* wl = data;

   if (caps & WL_SEAT_CAPABILITY_POINTER && wl->pointer == NULL)
   {
      wl->pointer = wl_seat_get_pointer(seat);
      wl_pointer_add_listener(wl->pointer, &pointer_listener, data);
   }
   else if (0 == (caps & WL_SEAT_CAPABILITY_POINTER) && wl->pointer)
   {
      wl_pointer_destroy(wl->pointer);
      wl->pointer = NULL;
	}
}

static
struct wl_seat_listener seat_listener = {
   seat_capabilities,
};

static void registry_global_listener(void *data, struct wl_registry *registry, uint32_t id, const char *interface, uint32_t version)
{
	wayland_globals_t* wl = (wayland_globals_t*)data;

	if (strcmp(interface, "wl_compositor")==0)
	{
		wl->compositor = wl_registry_bind(registry, id, &wl_compositor_interface, 1);
	}
	else
	if (strcmp(interface, "wl_shm")==0)
	{
		wl->shm = wl_registry_bind(registry, id, &wl_shm_interface, 1);
	}
	else
	if (strcmp(interface, "wl_seat")==0)
	{
		wl->seat = wl_registry_bind(registry, id, &wl_seat_interface, 1);
		wl_seat_add_listener(wl->seat, &seat_listener, wl);
	}
	else
	if (strcmp(interface, "wl_shell")==0)
	{
		wl->shell = wl_registry_bind(registry, id, &wl_shell_interface, 1);
	}
	else
	if (strcmp(interface, "wl_ivi")==0)
	{
		wl->ivi = wl_registry_bind(registry, id, &wl_ivi_interface, 1);
	}
}

static const struct wl_registry_listener registry_listener = {
   registry_global_listener
};

static int init_wayland(wayland_globals_t* wl)
{
	wl->display = wl_display_connect(NULL);

	if (wl->display == NULL)
	{
		mp_msg(MSGT_VO,MSGL_ERR, "wayland: failed to connect to display: %m\n");
		return -1;
	}
  
    wl->registry = wl_display_get_registry(wl->display);

	/* set up global event listener */
	wl_registry_add_listener(wl->registry, &registry_listener, wl);

	wl_display_roundtrip(wl->display);

	wayland_fd = wl_display_get_fd(wl->display);

	return 0;
}

static buffer_t* create_drawing_buffer(wayland_globals_t* wl, int width, int height)
{
	buffer_t *buff;
	char filename[] = "/tmp/wayland-shm-XXXXXX";
	int stride;
	int length;
	int fd;
	void* ptr;
	struct wl_shm_pool* pool;

	stride = width*4;
	length = stride*height;

	fd = mkstemp(filename);
	if (fd < 0)
	{
		mp_msg(MSGT_VO,MSGL_ERR, "wayland: mkstemp %s failed: %m\n", filename);
		return NULL;
	}
	if (ftruncate(fd, length) < 0) {
		mp_msg(MSGT_VO,MSGL_ERR, "ftruncate failed: %m\n");
		close(fd);
		return NULL;
	}

	ptr = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	unlink(filename);

	if (ptr == MAP_FAILED)
	{
		mp_msg(MSGT_VO,MSGL_ERR, "mmap failed: %m\n");
		close(fd);
		return NULL;
	}

	buff = malloc(sizeof(*buff));
	buff->width  = width;
	buff->height = height;
	buff->stride = stride;
	buff->data   = ptr;
	buff->shm_fd = fd;
	pool = wl_shm_create_pool(wl->shm, fd, length);
   buff->buffer = wl_shm_pool_create_buffer(pool, 0, width, height, stride, WL_SHM_FORMAT_ARGB8888);
   wl_shm_pool_destroy(pool);

	close(fd);

	return buff;
}

static struct wl_surface* create_surface(wayland_globals_t* wl, buffer_t* buff)
{
	struct wl_surface* surf;

	surf = wl_compositor_create_surface(wl->compositor);
	wl_surface_set_user_data(surf, wl_shell_get_shell_surface(wl->shell, surf));

	const char *id_str = getenv("WAYLAND_IVI_SURFACE_ID");
	if (id_str != NULL)
	{
		wl_shell_surface_set_title((struct wl_shell_surface*)wl_surface_get_user_data(surf),id_str);
	}
   

	wl_surface_attach(surf, buff->buffer, 0, 0);

	wl_shell_surface_set_toplevel((struct wl_shell_surface*)wl_surface_get_user_data(surf));

    

	return surf;
}

/*
 * MPlayer video out callback functions
 */

static int preinit(const char *subdevice)
{
	if (!wl.display)
	{
		if (init_wayland(&wl)!=0)
		{
			return -1;
		}
	}
	return 0;
}

static int config(uint32_t width, uint32_t height, uint32_t d_width,
		uint32_t d_height, uint32_t flags, char *title,
		uint32_t format)
{
	if (buffer)
	{
		if (buffer->width!=d_width || buffer->height!=d_height)
		{
			/* size has changed: destroy old buffer */
			wl_buffer_destroy(buffer->buffer);
			free(buffer);
			buffer = NULL;
		}
	}

	if (!buffer)
	{
		/* create new buffer */
		buffer = create_drawing_buffer(&wl, d_width, d_height);
	}

	if (buffer)
	{
		if (!surface)
		{
			/* create new surface */
			surface = create_surface(&wl, buffer);
		}
		else
		{
			/* reuse existing surface */
			wl_surface_attach(surface, buffer->buffer, 0, 0);
		}
	}
	else
	{
		return -1;
	}

	return 0;
}

static int query_format(uint32_t format)
{
	if (format == IMGFMT_BGR32) {
		return VFCAP_CSP_SUPPORTED|VFCAP_CSP_SUPPORTED_BY_HW|VFCAP_ACCEPT_STRIDE;
	}
	return 0;
}

static void draw_osd(void)
{
}

static int draw_frame(uint8_t *src[])
{
	return 1;
}

static int draw_slice(uint8_t *src[], int stride[], int w, int h, int x, int y)
{
	uint8_t *in = src[0];
	uint8_t *dest = buffer->data;
	int i;

	for (i = 0; i < h; i++) {
		fast_memcpy(dest, in, w * 4);
		dest += buffer->stride;
		in += stride[0];
	}

	return 0;
}

static void check_events(void)
{
	struct pollfd pfd;

	pfd.fd = wayland_fd;
	pfd.events = POLLIN;
	pfd.revents = 0;

	wl_display_flush(wl.display);

	if (poll(&pfd, 1, 0)!=-1)
	{
		if (pfd.revents & POLLIN)
		{
			wl_display_dispatch(wl.display);
		}
	}
}

static void flip_page(void)
{
	wl_surface_damage(surface, 0, 0, buffer->width, buffer->height);

    /* Commit previous action to surface*/
    wl_surface_commit(surface);
	/* send pending wayland messages */
	wl_display_flush(wl.display);
}

static void uninit(void)
{
	if (wl.ivi != NULL)
	{
		const char *pFile = getenv("MPLAYER_EOF");
		int fd;
		if (pFile != NULL)
		{
			fd = open(pFile, O_CREAT,  S_IROTH );
			close(fd);
			while (1) sleep(1000);
		}
	}
}

static int control(uint32_t request, void *data, ...)
{
	switch (request) 
	{
		case VOCTRL_QUERY_FORMAT:
			return query_format(*((uint32_t*)data));
		default:
			break;
	}
	return VO_NOTIMPL;
}

