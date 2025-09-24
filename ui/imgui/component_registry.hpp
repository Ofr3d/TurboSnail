/**
 * @file component_registry.hpp
 * @brief Component registry for managing UI component lifecycle
 *
 * Provides a centralized registry for all UI components with lifecycle management,
 * dependency injection, and event communication capabilities.
 */

#pragma once

#include <imgui.h>
#include <memory>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <typeindex>
#include <typeinfo>
#include <mutex>

namespace turbo_snail {
namespace gui {
namespace professional {

/**
 * @brief Component interface for all UI components
 */
class UIComponent {
public:
    virtual ~UIComponent() = default;

    // Lifecycle methods
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual void render() = 0;
    virtual void update(float delta_time) = 0;

    // State management
    virtual bool is_initialized() const = 0;
    virtual const std::string& get_name() const = 0;
    virtual const std::string& get_type() const = 0;

    // Event handling
    virtual void handle_event(const std::string& event_type, const void* event_data) = 0;
};

/**
 * @brief Component metadata
 */
struct ComponentMetadata {
    std::string name;
    std::string type;
    std::string description;
    int priority = 0;  // Lower = higher priority
    bool auto_initialize = true;
    bool required = false;  // Required components must initialize successfully

    std::vector<std::string> dependencies;
    std::vector<std::string> dependents;
};

/**
 * @brief Component factory interface
 */
class ComponentFactory {
public:
    virtual ~ComponentFactory() = default;
    virtual std::unique_ptr<UIComponent> create_component() = 0;
    virtual const ComponentMetadata& get_metadata() const = 0;
};

/**
 * @brief Template component factory
 */
template<typename T>
class TemplatedComponentFactory : public ComponentFactory {
private:
    ComponentMetadata metadata_;

public:
    TemplatedComponentFactory(const ComponentMetadata& metadata) : metadata_(metadata) {}

    std::unique_ptr<UIComponent> create_component() override {
        return std::make_unique<T>();
    }

    const ComponentMetadata& get_metadata() const override {
        return metadata_;
    }
};

/**
 * @brief Event data structure
 */
struct Event {
    std::string type;
    std::string source;
    std::chrono::steady_clock::time_point timestamp;
    const void* data = nullptr;
    size_t data_size = 0;

    template<typename T>
    Event(const std::string& type, const std::string& source, const T& data)
        : type(type), source(source), timestamp(std::chrono::steady_clock::now()),
          data(&data), data_size(sizeof(T)) {}

    Event(const std::string& type, const std::string& source)
        : type(type), source(source), timestamp(std::chrono::steady_clock::now()) {}
};

/**
 * @brief Event callback function type
 */
using EventCallback = std::function<void(const Event&)>;

/**
 * @brief Component registry for managing UI components
 */
class ComponentRegistry {
public:
    ComponentRegistry();
    ~ComponentRegistry();

    // Component registration
    template<typename T>
    void register_component(const ComponentMetadata& metadata) {
        auto factory = std::make_unique<TemplatedComponentFactory<T>>(metadata);
        register_factory(std::move(factory));
    }

    void register_factory(std::unique_ptr<ComponentFactory> factory);

    // Component creation and management
    bool create_component(const std::string& name);
    bool create_all_components();
    void destroy_component(const std::string& name);
    void destroy_all_components();

    // Component access
    template<typename T>
    T* get_component(const std::string& name) {
        return dynamic_cast<T*>(get_component_impl(name));
    }

    UIComponent* get_component(const std::string& name);
    std::vector<UIComponent*> get_components_by_type(const std::string& type);
    std::vector<std::string> get_component_names() const;

    // Event system
    void subscribe_to_event(const std::string& event_type, EventCallback callback);
    void unsubscribe_from_event(const std::string& event_type, EventCallback callback);
    void emit_event(const Event& event);

    template<typename T>
    void emit_event(const std::string& type, const std::string& source, const T& data) {
        emit_event(Event(type, source, data));
    }

    void emit_event(const std::string& type, const std::string& source) {
        emit_event(Event(type, source));
    }

    // Lifecycle management
    bool initialize_all();
    void update_all(float delta_time);
    void render_all();
    void shutdown_all();

    // Dependency management
    bool resolve_dependencies();
    std::vector<std::string> get_missing_dependencies() const;

    // State queries
    bool is_component_initialized(const std::string& name) const;
    int get_component_count() const { return static_cast<int>(components_.size()); }

    // Configuration
    void set_auto_initialize(bool auto_init) { auto_initialize_ = auto_init; }
    void set_strict_dependencies(bool strict) { strict_dependencies_ = strict; }

private:
    std::map<std::string, std::unique_ptr<ComponentFactory>> factories_;
    std::map<std::string, std::unique_ptr<UIComponent>> components_;
    std::map<std::string, ComponentMetadata> component_metadata_;

    std::multimap<std::string, EventCallback> event_subscribers_;
    std::vector<Event> event_queue_;

    bool auto_initialize_ = true;
    bool strict_dependencies_ = true;
    mutable std::mutex registry_mutex_;

    // Internal methods
    UIComponent* get_component_impl(const std::string& name);
    bool validate_dependencies(const ComponentMetadata& metadata) const;
    void process_event_queue();
    void dispatch_event(const Event& event);
};

/**
 * @brief Global component registry instance
 */
ComponentRegistry& get_component_registry();

/**
 * @brief Component registration helper macro
 */
#define REGISTER_UI_COMPONENT(ClassName, Name, Type, Description, Priority) \
    namespace { \
        struct ComponentRegistrar_##ClassName { \
            ComponentRegistrar_##ClassName() { \
                ComponentMetadata metadata; \
                metadata.name = Name; \
                metadata.type = Type; \
                metadata.description = Description; \
                metadata.priority = Priority; \
                metadata.auto_initialize = true; \
                metadata.required = false; \
                turbo_snail::gui::professional::get_component_registry().register_component<ClassName>(metadata); \
            } \
        }; \
        static ComponentRegistrar_##ClassName component_registrar_##ClassName; \
    }

/**
 * @brief Event subscription helper macro
 */
#define SUBSCRIBE_TO_EVENT(EventType, Callback) \
    turbo_snail::gui::professional::get_component_registry().subscribe_to_event( \
        EventType, [this](const turbo_snail::gui::professional::Event& event) { \
            Callback(event); \
        })

/**
 * @brief Event emission helper macro
 */
#define EMIT_EVENT(Type, Source, Data) \
    turbo_snail::gui::professional::get_component_registry().emit_event(Type, Source, Data)

#define EMIT_SIMPLE_EVENT(Type, Source) \
    turbo_snail::gui::professional::get_component_registry().emit_event(Type, Source)

} // namespace professional
} // namespace gui
} // namespace turbo_snail