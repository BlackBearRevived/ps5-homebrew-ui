// ps5-homebrew-ui - Optional screen and modal stack with exclusive input ownership.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "ui/components/component.hpp"
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace hui::ui
{
class Navigator;

class Screen
{
  public:
    virtual ~Screen() = default;
    virtual std::string_view name() const = 0;
    virtual void draw(Canvas &) const = 0;
    // Return false to let the navigator handle Back.
    virtual bool handle(Navigator &, const InputFrame &, Feedback &)
    {
        return false;
    }
    virtual void update(float)
    {
    }
    virtual int focus() const
    {
        return -1;
    }
    virtual void restore(int)
    {
    }
};

class Navigator
{
  public:
    template <class T> bool push(T screen)
    {
        if (modal())
            return false;
        add(std::make_shared<T>(std::move(screen)), false);
        return true;
    }
    template <class T> void present(T dialog)
    {
        if (!stack_.empty())
            add(std::make_shared<T>(std::move(dialog)), true);
    }
    bool pop()
    {
        if (stack_.size() < 2)
            return false;
        const int focus = stack_.back().previous;
        stack_.pop_back();
        stack_.back().screen->restore(focus);
        return true;
    }
    std::size_t size() const
    {
        return stack_.size();
    }
    bool modal() const
    {
        return !stack_.empty() && stack_.back().modal;
    }
    Screen *owner() const
    {
        return stack_.empty() ? nullptr : stack_.back().screen.get();
    }
    bool handle(const InputFrame &input, Feedback &feedback)
    {
        if (stack_.empty())
            return false;
        // Keep a popped screen alive until its callback returns.
        const auto current = stack_.back().screen;
        if (current->handle(*this, input, feedback) || owner() != current.get())
            return true;
        if (input.is_pressed(Action::back) && pop())
        {
            feedback.play(audio::Cue::back);
            return true;
        }
        return modal();
    }
    void update(float dt)
    {
        if (owner())
            owner()->update(dt);
    }
    void draw(Canvas &canvas) const
    {
        if (stack_.empty())
            return;
        auto first = stack_.size() - 1;
        while (first && stack_[first].modal)
            --first;
        auto *trace = canvas.list.trace;
        if (trace)
            trace->owner(owner()->name(), modal());
        for (auto i = first; i < stack_.size(); ++i)
        {
            canvas.list.trace = i + 1 == stack_.size() ? trace : nullptr;
            stack_[i].screen->draw(canvas);
        }
        canvas.list.trace = trace;
    }

  private:
    struct Entry
    {
        std::shared_ptr<Screen> screen;
        bool modal;
        int previous;
    };
    void add(std::shared_ptr<Screen> screen, bool modal)
    {
        const int focus = owner() ? owner()->focus() : -1;
        stack_.push_back({std::move(screen), modal, focus});
    }
    std::vector<Entry> stack_;
};
} // namespace hui::ui
