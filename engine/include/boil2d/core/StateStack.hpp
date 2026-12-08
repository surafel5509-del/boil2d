////////////////////////////////////////////////////////////
// boil2d — State stack
// Deferred push/pop/replace state machine. States can be
// opaque overlays (render below) or full-screen screens.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_STATESTACK_HPP
#define BOIL2D_CORE_STATESTACK_HPP

#include <boil2d/core/Context.hpp>

#include <SFML/Window/Event.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace boil2d
{

class StateStack;

using StateID = int;

class State
{
public:
    State(StateStack& stack, Context& context) : m_stack(stack), m_context(context) {}
    virtual ~State() = default;

    /// Return true if the event was consumed (stops propagation downward).
    virtual bool handleEvent(const sf::Event& event) = 0;
    /// Fixed-step update. Return false to block updates of states below.
    virtual bool update(float dt) = 0;
    /// Draw this state (called bottom-up over the visible slice of the stack).
    virtual void render(double alpha) = 0;

    /// Overlay states (pause menus, HUDs) return true so the state below
    /// still renders beneath them.
    virtual bool isTranslucent() const { return false; }

    // lifecycle hooks
    virtual void onActivate() {}    // this state became the top
    virtual void onDeactivate() {}  // this state was popped/replaced
    virtual void onCover() {}       // a state was pushed on top
    virtual void onReveal() {}      // the state above was popped
    virtual void onPause() {}       // app lost focus (mobile: backgrounded)
    virtual void onResume() {}      // app regained focus

protected:
    StateStack& stack() { return m_stack; }
    Context& context() { return m_context; }

private:
    StateStack& m_stack;
    Context& m_context;
};

class StateStack
{
public:
    using Factory = std::function<std::unique_ptr<State>(StateStack&, Context&)>;

    explicit StateStack(Context& context) : m_context(context) {}

    /// Register how to build a state id on demand.
    void registerFactory(StateID id, Factory factory);

    // Deferred operations — safe to call from inside a state.
    void push(StateID id);
    void pop();
    void clear();
    void replace(StateID id);

    bool isEmpty() const { return m_stack.empty(); }
    std::size_t size() const { return m_stack.size(); }
    StateID topId() const;

    void handleEvent(const sf::Event& event);
    void update(float dt);
    void render(double alpha);

    void onPause();
    void onResume();

    Context& context() { return m_context; }

private:
    enum class Action { Push, Pop, Clear, Replace };

    struct Pending { Action action; StateID id; };
    struct Entry { StateID id; std::unique_ptr<State> state; };

    void applyPending();
    std::unique_ptr<State> create(StateID id);

    Context& m_context;
    std::vector<Entry> m_stack;
    std::vector<Pending> m_pending;
    std::vector<std::pair<StateID, Factory>> m_factories;
};

} // namespace boil2d

#endif // BOIL2D_CORE_STATESTACK_HPP
