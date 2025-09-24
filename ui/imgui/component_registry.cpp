/**
 * @file component_registry.cpp
 * @brief Implementation of component registry
 */

#include "component_registry.hpp"
#include <algorithm>
#include <thread>
#include <iostream>

namespace turbo_snail {
namespace gui {
namespace professional {

// ═══════════════════════════════════════════════════════════════════════════
// ComponentRegistry Implementation
// ═══════════════════════════════════════════════════════════════════════════

ComponentRegistry::ComponentRegistry() = default;

ComponentRegistry::~ComponentRegistry() {
    shutdown_all();
}

void ComponentRegistry::register_factory(std::unique_ptr<ComponentFactory> factory) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    const auto& metadata = factory->get_metadata();

    if (factories_.find(metadata.name) != factories_.end()) {
        std::cerr << "Warning: Component factory '" << metadata.name << "' already registered\n";
        return;
    }

    factories_[metadata.name] = std::move(factory);
    component_metadata_[metadata.name] = metadata;

    std::cout << "Registered component factory: " << metadata.name
              << " (type: " << metadata.type << ")\n";
}

bool ComponentRegistry::create_component(const std::string& name) {
    std::lock_guard<std::mutex> lock(registry_mutex_);

    auto factory_it = factories_.find(name);
    if (factory_it == factories_.end()) {
        std::cerr << "Error: Component factory '" << name << "' not found\n";
        return false;
    }

    // Check if component already exists
    if (components_.find(name) != components_.end()) {
        std::cout << "Component '" << name << "' already exists\n";
        return true;
    }

    const auto& metadata = factory_it->second->get_metadata();

    // Validate dependencies
    if (!validate_dependencies(metadata)) {
        if (strict_dependencies_ && metadata.required) {
            std::cerr << "Error: Required component '" << name << "' has missing dependencies\n";
            return false;
        } else {
            std::cout << "Warning: Component '" << name << "' has missing dependencies\n";
        }
    }

    // Create component
    try {
        auto component = factory_it->second->create_component();

        if (!component) {
            std::cerr << "Error: Failed to create component '" << name << "'\n";
            return false;
        }

        components_[name] = std::move(component);
        std::cout << "Created component: " << name << "\n";

        // Auto-initialize if enabled
        if (auto_initialize_ && metadata.auto_initialize) {
            if (!components_[name]->initialize()) {
                std::cerr << "Warning: Failed to initialize component '" << name << "'\n";
                // Keep the component but mark it as failed
            }
        }

        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error: Exception while creating component '" << name << "': " << e.what() << "\n";
        return false;
    }
}

bool ComponentRegistry::create_all_components() {
    std::vector<std::string> component_names;
    for (const auto& [name, factory] : factories_) {
        component_names.push_back(name);
    }

    // Sort by priority (lower priority number = higher priority)
    std::sort(component_names.begin(), component_names.end(),
              [this](const std::string& a, const std::string& b) {
                  return component_metadata_[a].priority < component_metadata_[b].priority;
              });

    bool all_success = true;
    for (const auto& name : component_names) {
        if (!create_component(name)) {
            const auto& metadata = component_metadata_[name];
            if (metadata.required) {
                all_success = false;
            }
        }
    }

    return all_success;
}

void ComponentRegistry::destroy_component(const std::string& name) {
    std::lock_guard<std::mutex> lock(registry_mutex_);

    auto it = components_.find(name);
    if (it != components_.end()) {
        it->second->shutdown();
        components_.erase(it);
        std::cout << "Destroyed component: " << name << "\n";
    }
}

void ComponentRegistry::destroy_all_components() {
    std::lock_guard<std::mutex> lock(registry_mutex_);

    for (auto& [name, component] : components_) {
        component->shutdown();
    }
    components_.clear();
    std::cout << "Destroyed all components\n";
}

UIComponent* ComponentRegistry::get_component(const std::string& name) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    return get_component_impl(name);
}

UIComponent* ComponentRegistry::get_component_impl(const std::string& name) {
    auto it = components_.find(name);
    return (it != components_.end()) ? it->second.get() : nullptr;
}

std::vector<UIComponent*> ComponentRegistry::get_components_by_type(const std::string& type) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    std::vector<UIComponent*> result;

    for (auto& [name, component] : components_) {
        if (component->get_type() == type) {
            result.push_back(component.get());
        }
    }

    return result;
}

std::vector<std::string> ComponentRegistry::get_component_names() const {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    std::vector<std::string> names;

    for (const auto& [name, component] : components_) {
        names.push_back(name);
    }

    return names;
}

void ComponentRegistry::subscribe_to_event(const std::string& event_type, EventCallback callback) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    event_subscribers_.emplace(event_type, callback);
}

void ComponentRegistry::unsubscribe_from_event(const std::string& event_type, EventCallback callback) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    auto range = event_subscribers_.equal_range(event_type);

    for (auto it = range.first; it != range.second;) {
        if (it->second.target_type() == callback.target_type()) {
            it = event_subscribers_.erase(it);
        } else {
            ++it;
        }
    }
}

void ComponentRegistry::emit_event(const Event& event) {
    std::lock_guard<std::mutex> lock(registry_mutex_);
    event_queue_.push_back(event);
}

void ComponentRegistry::process_event_queue() {
    if (event_queue_.empty()) {
        return;
    }

    // Process events in order
    for (const auto& event : event_queue_) {
        dispatch_event(event);
    }

    event_queue_.clear();
}

void ComponentRegistry::dispatch_event(const Event& event) {
    // Forward event to all components
    for (auto& [name, component] : components_) {
        component->handle_event(event.type, event.data);
    }

    // Forward to event subscribers
    auto range = event_subscribers_.equal_range(event.type);
    for (auto it = range.first; it != range.second; ++it) {
        try {
            it->second(event);
        } catch (const std::exception& e) {
            std::cerr << "Error in event subscriber for '" << event.type << "': " << e.what() << "\n";
        }
    }
}

bool ComponentRegistry::initialize_all() {
    std::vector<std::string> component_names;
    for (const auto& [name, component] : components_) {
        component_names.push_back(name);
    }

    // Sort by priority
    std::sort(component_names.begin(), component_names.end(),
              [this](const std::string& a, const std::string& b) {
                  auto a_it = component_metadata_.find(a);
                  auto b_it = component_metadata_.find(b);
                  if (a_it != component_metadata_.end() && b_it != component_metadata_.end()) {
                      return a_it->second.priority < b_it->second.priority;
                  }
                  return false;
              });

    bool all_success = true;
    for (const auto& name : component_names) {
        auto component_it = components_.find(name);
        if (component_it != components_.end() && !component_it->second->is_initialized()) {
            if (!component_it->second->initialize()) {
                std::cerr << "Warning: Failed to initialize component '" << name << "'\n";
                const auto& metadata = component_metadata_[name];
                if (metadata.required) {
                    all_success = false;
                }
            } else {
                std::cout << "Initialized component: " << name << "\n";
            }
        }
    }

    return all_success;
}

void ComponentRegistry::update_all(float delta_time) {
    // Process queued events first
    process_event_queue();

    // Update all components
    for (auto& [name, component] : components_) {
        if (component->is_initialized()) {
            try {
                component->update(delta_time);
            } catch (const std::exception& e) {
                std::cerr << "Error updating component '" << name << "': " << e.what() << "\n";
            }
        }
    }
}

void ComponentRegistry::render_all() {
    for (auto& [name, component] : components_) {
        if (component->is_initialized()) {
            try {
                component->render();
            } catch (const std::exception& e) {
                std::cerr << "Error rendering component '" << name << "': " << e.what() << "\n";
            }
        }
    }
}

void ComponentRegistry::shutdown_all() {
    // Shutdown in reverse priority order
    std::vector<std::string> component_names;
    for (const auto& [name, component] : components_) {
        component_names.push_back(name);
    }

    std::sort(component_names.begin(), component_names.end(),
              [this](const std::string& a, const std::string& b) {
                  auto a_it = component_metadata_.find(a);
                  auto b_it = component_metadata_.find(b);
                  if (a_it != component_metadata_.end() && b_it != component_metadata_.end()) {
                      return a_it->second.priority > b_it->second.priority; // Reverse order
                  }
                  return false;
              });

    for (const auto& name : component_names) {
        auto component_it = components_.find(name);
        if (component_it != components_.end()) {
            try {
                component_it->second->shutdown();
                std::cout << "Shutdown component: " << name << "\n";
            } catch (const std::exception& e) {
                std::cerr << "Error shutting down component '" << name << "': " << e.what() << "\n";
            }
        }
    }
}

bool ComponentRegistry::resolve_dependencies() {
    bool all_resolved = true;

    for (const auto& [name, metadata] : component_metadata_) {
        for (const auto& dependency : metadata.dependencies) {
            if (components_.find(dependency) == components_.end()) {
                std::cerr << "Missing dependency '" << dependency << "' for component '" << name << "'\n";
                all_resolved = false;
            }
        }
    }

    return all_resolved;
}

std::vector<std::string> ComponentRegistry::get_missing_dependencies() const {
    std::vector<std::string> missing;

    for (const auto& [name, metadata] : component_metadata_) {
        for (const auto& dependency : metadata.dependencies) {
            if (components_.find(dependency) == components_.end()) {
                missing.push_back(name + "->" + dependency);
            }
        }
    }

    return missing;
}

bool ComponentRegistry::is_component_initialized(const std::string& name) const {
    auto it = components_.find(name);
    return (it != components_.end()) ? it->second->is_initialized() : false;
}

bool ComponentRegistry::validate_dependencies(const ComponentMetadata& metadata) const {
    for (const auto& dependency : metadata.dependencies) {
        if (components_.find(dependency) == components_.end()) {
            return false;
        }
    }
    return true;
}

// ═══════════════════════════════════════════════════════════════════════════
// Global Instance
// ═══════════════════════════════════════════════════════════════════════════

ComponentRegistry& get_component_registry() {
    static ComponentRegistry instance;
    return instance;
}

} // namespace professional
} // namespace gui
} // namespace turbo_snail