/*
 * Copyright (C) 2017 Damir Porobic <https://github.com/damirporobic>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

/*
 * blendCursorImage() and getNativeCursorPosition() functions have been taken
 * from KDE Spectacle X11ImageGrabber and slightly modified to fit this
 * implementation.
 */

#include "X11Wrapper.h"

#include <X11/Xlib.h>

#include <unistd.h>
#include <cstring>

namespace {
bool hasProperty(xcb_connection_t *connection, xcb_window_t window, xcb_atom_t atom)
{
	if (atom == XCB_ATOM_NONE) {
		return false;
	}
	auto cookie = xcb_get_property(connection, 0, window, atom, XCB_ATOM_ANY, 0, 1);
	ScopedCPointer<xcb_get_property_reply_t> reply(xcb_get_property_reply(connection, cookie, nullptr));
	return !reply.isNull() && reply->type != XCB_ATOM_NONE;
}

bool isViewableWindow(xcb_connection_t *connection, xcb_window_t window, bool &overrideRedirect)
{
	auto cookie = xcb_get_window_attributes(connection, window);
	ScopedCPointer<xcb_get_window_attributes_reply_t> reply(xcb_get_window_attributes_reply(connection, cookie, nullptr));
	if (reply.isNull()) {
		return false;
	}
	overrideRedirect = reply->override_redirect;
	return reply->map_state == XCB_MAP_STATE_VIEWABLE && reply->_class != XCB_WINDOW_CLASS_INPUT_ONLY;
}

bool belongsToApplication(xcb_connection_t *connection, xcb_window_t window, xcb_atom_t pidAtom, uint32_t pid)
{
	if (pidAtom == XCB_ATOM_NONE) {
		return false;
	}
	auto cookie = xcb_get_property(connection, 0, window, pidAtom, XCB_ATOM_CARDINAL, 0, 1);
	ScopedCPointer<xcb_get_property_reply_t> reply(xcb_get_property_reply(connection, cookie, nullptr));
	if (reply.isNull() || reply->type != XCB_ATOM_CARDINAL || reply->format != 32 ||
		xcb_get_property_value_length(reply.data()) < 4) {
		return false;
	}
	const auto value = *reinterpret_cast<const uint32_t *>(xcb_get_property_value(reply.data()));
	return value == pid;
}

xcb_window_t findWindowAt(xcb_connection_t *connection, xcb_window_t window, int16_t x, int16_t y)
{
	auto treeCookie = xcb_query_tree(connection, window);
	ScopedCPointer<xcb_query_tree_reply_t> tree(xcb_query_tree_reply(connection, treeCookie, nullptr));
	if (tree.isNull()) {
		return window;
	}
	const auto children = xcb_query_tree_children(tree.data());
	const auto childCount = xcb_query_tree_children_length(tree.data());
	for (int i = childCount - 1; i >= 0; --i) {
		const auto child = children[i];
		bool overrideRedirect = false;
		if (!isViewableWindow(connection, child, overrideRedirect) || overrideRedirect) {
			continue;
		}
		auto geomCookie = xcb_get_geometry(connection, child);
		ScopedCPointer<xcb_get_geometry_reply_t> geom(xcb_get_geometry_reply(connection, geomCookie, nullptr));
		if (geom.isNull()) {
			continue;
		}
		if (x < geom->x || y < geom->y || x >= geom->x + geom->width || y >= geom->y + geom->height) {
			continue;
		}
		auto transCookie = xcb_translate_coordinates(connection, window, child, x, y);
		ScopedCPointer<xcb_translate_coordinates_reply_t> trans(xcb_translate_coordinates_reply(connection, transCookie, nullptr));
		if (trans.isNull()) {
			continue;
		}
		return findWindowAt(connection, child, trans->dst_x, trans->dst_y);
	}
	return window;
}

xcb_window_t findClientWindow(xcb_connection_t *connection, xcb_window_t window, xcb_window_t root, xcb_atom_t wmStateAtom)
{
	auto current = window;
	while (current != 0 && current != root) {
		if (hasProperty(connection, current, wmStateAtom)) {
			return current;
		}
		auto treeCookie = xcb_query_tree(connection, current);
		ScopedCPointer<xcb_query_tree_reply_t> tree(xcb_query_tree_reply(connection, treeCookie, nullptr));
		if (tree.isNull() || tree->parent == 0 || tree->parent == root) {
			return current;
		}
		current = tree->parent;
	}
	return current;
}

xcb_atom_t internAtom(xcb_connection_t *connection, const char *name)
{
	auto cookie = xcb_intern_atom(connection, 0, static_cast<uint16_t>(strlen(name)), name);
	ScopedCPointer<xcb_intern_atom_reply_t> reply(xcb_intern_atom_reply(connection, cookie, nullptr));
	return reply.isNull() ? XCB_ATOM_NONE : reply->atom;
}
}

void X11Wrapper::activateWindowAt(const QPoint &position) const
{
	auto connection = QX11Info::connection();
	const auto root = static_cast<xcb_window_t>(QX11Info::appRootWindow());

	auto deepest = findWindowAt(connection, root, static_cast<int16_t>(position.x()), static_cast<int16_t>(position.y()));
	if (deepest == 0 || deepest == root) {
		return;
	}

	const auto wmStateAtom = internAtom(connection, "WM_STATE");
	const auto client = findClientWindow(connection, deepest, root, wmStateAtom);
	if (client == 0 || client == root) {
		return;
	}

	const auto wmPidAtom = internAtom(connection, "_NET_WM_PID");
	if (belongsToApplication(connection, client, wmPidAtom, static_cast<uint32_t>(getpid()))) {
		return;
	}

	auto topLevel = client;
	while (topLevel != 0 && topLevel != root) {
		auto treeCookie = xcb_query_tree(connection, topLevel);
		ScopedCPointer<xcb_query_tree_reply_t> tree(xcb_query_tree_reply(connection, treeCookie, nullptr));
		if (tree.isNull() || tree->parent == 0 || tree->parent == root) {
			break;
		}
		topLevel = tree->parent;
	}

	uint32_t stackMode = XCB_STACK_MODE_ABOVE;
	xcb_configure_window(connection, topLevel, XCB_CONFIG_WINDOW_STACK_MODE, &stackMode);

	const auto activeWindowAtom = internAtom(connection, "_NET_ACTIVE_WINDOW");
	if (activeWindowAtom != XCB_ATOM_NONE) {
		xcb_client_message_event_t event;
		std::memset(&event, 0, sizeof(event));
		event.response_type = XCB_CLIENT_MESSAGE;
		event.format = 32;
		event.window = client;
		event.type = activeWindowAtom;
		event.data.data32[0] = 2; // source indication: pager, so the window manager activates and raises it
		event.data.data32[1] = XCB_CURRENT_TIME;
		xcb_send_event(connection, 0, root,
					   XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY,
					   reinterpret_cast<const char *>(&event));
	}

	xcb_set_input_focus(connection, XCB_INPUT_FOCUS_POINTER_ROOT, client, XCB_CURRENT_TIME);
	xcb_flush(connection);
}

bool X11Wrapper::isCompositorActive() const
{
	auto display = QX11Info::display();
	auto prop_atom = XInternAtom(display, "_NET_WM_CM_S0", false);
	return XGetSelectionOwner(display, prop_atom) != None;
}

QRect X11Wrapper::getFullScreenRect() const
{
	return getWindowRect(QX11Info::appRootWindow());
}

QRect X11Wrapper::getActiveWindowRect() const
{
	auto windowId = getActiveWindowId();
	return getWindowRect(windowId);
}

QRect X11Wrapper::getWindowRect(xcb_window_t windowId) const
{
	// In case of window id 0 return empty rect
	if (windowId == 0) {
		return {};
	}

	auto connection = QX11Info::connection();
	auto geomCookie = xcb_get_geometry_unchecked(connection, windowId);
	ScopedCPointer<xcb_get_geometry_reply_t> geomReply(xcb_get_geometry_reply(connection, geomCookie, nullptr));

	return { geomReply->x, geomReply->y, geomReply->width, geomReply->height };
}

xcb_window_t X11Wrapper::getActiveWindowId() const
{
	xcb_query_tree_cookie_t treeCookie;
	auto connection = QX11Info::connection();
	ScopedCPointer<xcb_get_input_focus_reply_t> focusReply(xcb_get_input_focus_reply(connection, xcb_get_input_focus(connection), nullptr));

	// Get ID of focused window, however, this must not always be the top level
	// window so we loop through parents and search for the top level window.
	auto windowId = focusReply->focus;
	while (true) {
		treeCookie = xcb_query_tree_unchecked(connection, windowId);
		ScopedCPointer<xcb_query_tree_reply_t> treeReply(xcb_query_tree_reply(connection, treeCookie, nullptr));
		if (!treeReply) {
			return 0;
		}
		// If the root window it is equal to the parent or the window ID itself
		// the this must be the top level window.
		if (windowId == treeReply->root || treeReply->parent == treeReply->root) {
			return windowId;
		} else {
			windowId = treeReply->parent;
		}
	}
}

QPoint X11Wrapper::getNativeCursorPosition() const
{
	// QCursor::pos() is not used because it requires additional calculations.
	// Its value is the offset to the origin of the current screen is in
	// device-independent pixels while the origin itself uses native pixels.

	auto xcbConn = QX11Info::connection();
	auto pointerCookie = xcb_query_pointer_unchecked(xcbConn, QX11Info::appRootWindow());
	ScopedCPointer<xcb_query_pointer_reply_t> pointerReply(xcb_query_pointer_reply(xcbConn, pointerCookie, nullptr));

	return { pointerReply->root_x, pointerReply->root_y };
}

CursorDto X11Wrapper::getCursorWithPosition() const
{
	auto cursorPosition = getNativeCursorPosition();

	// now we can get the image and start processing
	auto xcbConn = QX11Info::connection();

	auto cursorCookie = xcb_xfixes_get_cursor_image_unchecked(xcbConn);
	ScopedCPointer<xcb_xfixes_get_cursor_image_reply_t> cursorReply(xcb_xfixes_get_cursor_image_reply(xcbConn, cursorCookie, nullptr));
	if (cursorReply.isNull()) {
		return CursorDto();
	}

	auto pixelData = xcb_xfixes_get_cursor_image_cursor_image(cursorReply.data());
	if (!pixelData) {
		return CursorDto();
	}

	// process the image into a QImage
	auto cursorImage = QImage((quint8 *) pixelData,
	                          cursorReply->width,
	                          cursorReply->height,
	                          QImage::Format_ARGB32_Premultiplied);

	// a small fix for the cursor position for fancier cursor
	cursorPosition -= QPoint(cursorReply->xhot, cursorReply->yhot);

	return { QPixmap::fromImage(cursorImage, Qt::AutoColor), cursorPosition };
}
