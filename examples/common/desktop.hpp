// ps5-homebrew-ui - Linux and WSL desktop window with gamepad and keyboard input.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "core/input.hpp"
#include "gfx/gl_program.hpp"
#include <GL/glx.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <linux/joystick.h>
#include <fcntl.h>
#include <unistd.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

namespace desktop
{
using namespace hui::pad_bits;
inline unsigned button(unsigned code)
{
    switch (code)
    {
    case BTN_SOUTH:
    case XK_Return:
        return kCross;
    case BTN_EAST:
    case XK_BackSpace:
        return kCircle;
    case BTN_NORTH:
    case XK_x:
        return kSquare;
    case BTN_WEST:
    case XK_y:
        return kTriangle;
    case BTN_TL:
    case XK_q:
        return kL1;
    case BTN_TR:
    case XK_e:
        return kR1;
    case BTN_TL2:
    case XK_a:
        return kL2;
    case BTN_TR2:
    case XK_d:
        return kR2;
    case BTN_START:
    case XK_space:
        return kOptions;
    case BTN_SELECT:
    case XK_Tab:
        return kTouchpad;
    case BTN_THUMBL:
    case XK_z:
        return kL3;
    case BTN_THUMBR:
    case XK_c:
        return kR3;
    case BTN_DPAD_UP:
    case XK_Up:
        return kUp;
    case BTN_DPAD_DOWN:
    case XK_Down:
        return kDown;
    case BTN_DPAD_LEFT:
    case XK_Left:
        return kLeft;
    case BTN_DPAD_RIGHT:
    case XK_Right:
        return kRight;
    default:
        return 0;
    }
}

class Window
{
    using Clock = std::chrono::steady_clock;
    Display *display_ = nullptr;
    ::Window window_ = 0;
    GLXContext context_ = nullptr;
    Atom close_{};
    Clock::time_point start_ = Clock::now(), last_ = start_;
    int joystick_ = -1;
    std::array<unsigned short, KEY_MAX - BTN_MISC + 1> buttons_{};
    std::array<unsigned char, ABS_CNT> axes_{};
    hui::PadSample pad_;
    hui::InputTracker tracker_;
    unsigned keys_ = 0;
    bool focused_ = true;
    void axis(unsigned axis, int value)
    {
        const auto byte = static_cast<unsigned char>((value + 32768) / 256);
        switch (axis)
        {
        case ABS_X:
            pad_.left_x = byte;
            break;
        case ABS_Y:
            pad_.left_y = byte;
            break;
        case ABS_RX:
            pad_.right_x = byte;
            break;
        case ABS_RY:
            pad_.right_y = byte;
            break;
        case ABS_Z:
            pad_.l2 = byte;
            break;
        case ABS_RZ:
            pad_.r2 = byte;
            break;
        case ABS_HAT0X:
            pad_.buttons = (pad_.buttons & ~(kLeft | kRight)) | (value < 0   ? kLeft
                                                                 : value > 0 ? kRight
                                                                             : 0);
            break;
        case ABS_HAT0Y:
            pad_.buttons = (pad_.buttons & ~(kUp | kDown)) | (value < 0   ? kUp
                                                              : value > 0 ? kDown
                                                                          : 0);
            break;
        }
    }

  public:
    int width = 1280, height = 720;
    float dt = 0, ms = 0;
    unsigned function = 0;
    hui::InputFrame input;
    Window() = default;
    Window(const Window &) = delete;
    Window &operator=(const Window &) = delete;
    ~Window()
    {
        if (joystick_ >= 0)
            ::close(joystick_);
        if (!display_)
            return;
        if (context_)
        {
            glXMakeCurrent(display_, None, nullptr);
            glXDestroyContext(display_, context_);
        }
        if (window_)
            XDestroyWindow(display_, window_);
        XCloseDisplay(display_);
    }
    bool open(const char *name)
    {
        display_ = XOpenDisplay(nullptr);
        if (!display_)
        {
            std::fprintf(stderr, "No X display. Start X11/WSLg or use xvfb-run.\n");
            return false;
        }
        const int screen = DefaultScreen(display_);
        int attrs[] = {
            GLX_RGBA, GLX_DOUBLEBUFFER, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, None};
        auto *v = glXChooseVisual(display_, screen, attrs);
        if (!v)
            return false;
        const auto root = RootWindow(display_, screen);
        XSetWindowAttributes a{};
        a.colormap = XCreateColormap(display_, root, v->visual, AllocNone);
        a.event_mask = StructureNotifyMask | KeyPressMask | KeyReleaseMask | FocusChangeMask;
        window_ = XCreateWindow(display_, root, 0, 0, width, height, 0, v->depth, InputOutput,
                                v->visual, CWColormap | CWEventMask, &a);
        context_ = glXCreateContext(display_, v, nullptr, True);
        XFree(v);
        if (!context_ || !glXMakeCurrent(display_, window_, context_))
            return false;
        int major = 0, minor = 0;
        glGetIntegerv(GL_MAJOR_VERSION, &major);
        glGetIntegerv(GL_MINOR_VERSION, &minor);
        if (major * 10 + minor < 45)
        {
            std::fprintf(stderr, "OpenGL 4.5 required\n");
            return false;
        }
        hui::gfx::set_glsl_prefix("#version 450 core\n");
        close_ = XInternAtom(display_, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(display_, window_, &close_, 1);
        XkbSetDetectableAutoRepeat(display_, True, nullptr);
        title(name);
        XMapWindow(display_, window_);
        return true;
    }
    void title(const char *name)
    {
        XStoreName(display_, window_, name);
    }
    void resize(int w, int h)
    {
        XResizeWindow(display_, window_, w, h);
    }
    bool poll(bool swap = false)
    {
        auto now = Clock::now();
        ms = std::chrono::duration<float, std::milli>(now - last_).count();
        dt = std::clamp(ms / 1000.f, 0.001f, 0.05f);
        last_ = now;
        auto stamp = std::chrono::duration_cast<std::chrono::microseconds>(now - start_).count();
        function = 0;
        std::vector<hui::PadSample> samples;
        auto sample = [&]
        {
            auto s = pad_;
            s.buttons |= keys_;
            s.connected = focused_;
            s.timestamp_us = stamp;
            samples.push_back(s);
        };
        while (XPending(display_))
        {
            XEvent e{};
            XNextEvent(display_, &e);
            if (e.type == ClientMessage && static_cast<Atom>(e.xclient.data.l[0]) == close_)
                return false;
            if (e.type == ConfigureNotify)
            {
                width = e.xconfigure.width;
                height = e.xconfigure.height;
            }
            if (e.type == FocusOut || e.type == FocusIn)
            {
                focused_ = e.type == FocusIn;
                keys_ = 0;
                sample();
            }
            if (e.type != KeyPress && e.type != KeyRelease)
                continue;
            const auto key = XLookupKeysym(&e.xkey, 0);
            if (key == XK_Escape)
                return false;
            if (e.type == KeyPress)
            {
                if (key >= XK_F1 && key <= XK_F12)
                    function = key - XK_F1 + 1;
                keys_ |= button(key);
            }
            else
                keys_ &= ~button(key);
            sample();
        }
        if (joystick_ < 0 && stamp >= retry_)
        {
            retry_ = stamp + 1000000;
            const auto *path = std::getenv("HUI_GAMEPAD");
            joystick_ = ::open(path ? path : "/dev/input/js0", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (joystick_ >= 0 && (ioctl(joystick_, JSIOCGBTNMAP, buttons_.data()) < 0 ||
                                   ioctl(joystick_, JSIOCGAXMAP, axes_.data()) < 0))
            {
                ::close(joystick_);
                joystick_ = -1;
            }
        }
        if (joystick_ >= 0)
        {
            js_event e{};
            ssize_t n;
            while ((n = read(joystick_, &e, sizeof(e))) == sizeof(e))
            {
                if ((e.type & JS_EVENT_BUTTON) && e.number < buttons_.size())
                {
                    const auto bit = button(buttons_[e.number]);
                    if (e.value)
                        pad_.buttons |= bit;
                    else
                        pad_.buttons &= ~bit;
                }
                if ((e.type & JS_EVENT_AXIS) && e.number < axes_.size())
                    axis(axes_[e.number], e.value);
                sample();
            }
            if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR))
            {
                ::close(joystick_);
                joystick_ = -1;
                pad_ = {};
            }
        }
        sample();
        auto settings = tracker_.settings();
        settings.swap_confirm = swap;
        tracker_.set_settings(settings);
        input = tracker_.update(samples, stamp);
        return true;
    }
    void present()
    {
        glXSwapBuffers(display_, window_);
        std::this_thread::sleep_until(last_ + std::chrono::microseconds(16667));
    }

  private:
    std::int64_t retry_ = 0;
};
} // namespace desktop
