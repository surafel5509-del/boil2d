#include <boil2d/core/StateStack.hpp>
#include <boil2d/core/Logger.hpp>

#include <algorithm>

namespace boil2d
{

void StateStack::registerFactory(StateID id, Factory factory)
{
    m_factories.emplace_back(id, std::move(factory));
}

void StateStack::push(StateID id) { m_pending.push_back({Action::Push, id}); }
void StateStack::pop() { m_pending.push_back({Action::Pop, 0}); }
void StateStack::clear() { m_pending.push_back({Action::Clear, 0}); }
void StateStack::replace(StateID id) { m_pending.push_back({Action::Replace, id}); }

StateID StateStack::topId() const
{
    return m_stack.empty() ? 0 : m_stack.back().id;
}

std::unique_ptr<State> StateStack::create(StateID id)
{
    for (const auto& entry : m_factories)
        if (entry.first == id) return entry.second(*this, m_context);
    Logger::error("StateStack: no factory registered for state " + std::to_string(id));
    return nullptr;
}

void StateStack::applyPending()
{
    for (const Pending& p : m_pending)
    {
        switch (p.action)
        {
            case Action::Push:
            {
                auto state = create(p.id);
                if (!state) break;
                if (!m_stack.empty()) m_stack.back().state->onCover();
                m_stack.push_back({p.id, std::move(state)});
                m_stack.back().state->onActivate();
                break;
            }
            case Action::Pop:
                if (!m_stack.empty())
                {
                    m_stack.back().state->onDeactivate();
                    m_stack.pop_back();
                    if (!m_stack.empty()) m_stack.back().state->onReveal();
                }
                break;
            case Action::Clear:
                while (!m_stack.empty())
                {
                    m_stack.back().state->onDeactivate();
                    m_stack.pop_back();
                }
                break;
            case Action::Replace:
                if (!m_stack.empty())
                {
                    m_stack.back().state->onDeactivate();
                    m_stack.pop_back();
                }
                {
                    auto state = create(p.id);
                    if (!state) break;
                    m_stack.push_back({p.id, std::move(state)});
                    m_stack.back().state->onActivate();
                }
                break;
        }
    }
    m_pending.clear();
}

void StateStack::handleEvent(const sf::Event& event)
{
    // Front-most first, until consumed.
    for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it)
        if (it->state->handleEvent(event)) break;
}

void StateStack::update(float dt)
{
    applyPending();
    if (m_stack.empty()) return;

    // Top-most first; stop when a state blocks the chain.
    for (auto it = m_stack.rbegin(); it != m_stack.rend(); ++it)
        if (!it->state->update(dt)) break;

    applyPending();
}

void StateStack::render(double alpha)
{
    if (m_stack.empty()) return;

    // Find the top-most opaque state — nothing below it can be seen.
    std::size_t cutoff = 0;
    for (std::size_t i = m_stack.size(); i-- > 0;)
    {
        if (!m_stack[i].state->isTranslucent())
        {
            cutoff = i;
            break;
        }
    }

    // Render bottom-up so overlays draw on top of the states beneath them.
    for (std::size_t i = cutoff; i < m_stack.size(); ++i)
        m_stack[i].state->render(alpha);
}

void StateStack::onPause()
{
    for (auto& entry : m_stack) entry.state->onPause();
}

void StateStack::onResume()
{
    for (auto& entry : m_stack) entry.state->onResume();
}

} // namespace boil2d
