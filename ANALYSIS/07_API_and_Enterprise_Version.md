# 7. API and "Enterprise" Version Concept

This document outlines the vision and technical feasibility of evolving UCraft into a high-performance, extensible server platform capable of supporting community-developed plugins.

### The Vision: A High-Performance, Extensible Alternative

The goal of an "Enterprise" or "API" version is not to compete with the vast plugin ecosystems of Spigot or Paper, but to compete on **performance and efficiency**.

The value proposition is for server owners who need essential plugins (e.g., land claiming, server economy, custom commands) but want to avoid the high memory and CPU overhead of the Java Virtual Machine (JVM). This version would serve the significant middle ground between the ultra-lightweight core server and a resource-heavy Spigot/Paper instance.

This is an evolution of the project's purpose: the barebones, no-API version remains the "core" for embedded systems and ultra-low-resource environments, while this new version becomes a powerful, efficient option for the wider community.

### Technical Feasibility: How to Build a Plugin API in C

Creating a plugin API in C requires a system that is powerful, stable, and as safe as possible. There are two primary, battle-tested approaches.

#### Approach 1: The Native Method (Shared Libraries)

This is the highest-performance option. Plugins would be compiled by the community as shared libraries (`.so` on Linux, `.dll` on Windows).

*   **How it Works:**
    1.  **Loading:** The server uses `dlopen()` (Linux) or `LoadLibrary()` (Windows) at startup to load all files from a `plugins/` directory.
    2.  **Initialization:** The server looks for a specific function in each loaded library, for example, `ucraft_plugin_init()`.
    3.  **The API Handle:** The server calls this init function and passes the plugin a struct of function pointers (`UCraftAPI`). This struct is the plugin's "handle" to the server, allowing it to call server functions.
        ```c
        // In the server's API header (e.g., ucraft_api.h)
        typedef struct {
            void (*send_player_message)(player_t* player, const char* message);
            void (*teleport_player)(player_t* player, double x, double y, double z);
            // ... hundreds of other functions
        } UCraftAPI;
        ```
    4.  **Event System:** The core of the API is an event callback system. The API handle would provide a function like `register_event(EventType type, void (*callback_function)(...))`. When the server's core logic triggers an event (e.g., a player joining), it loops through all registered function pointers for that event and calls them.

*   **Pros:** Maximum possible performance. Plugins run at the same speed as the server itself.
*   **Cons:** Less safe. A bug in a C plugin (like a null pointer dereference) will crash the entire server. This places a high bar on the skill required for plugin development.

#### Approach 2: The Embedded Scripting Method (e.g., Lua)

This is a more modern, safer, and user-friendly approach.

*   **How it Works:**
    1.  **Embed an Interpreter:** The server is built with a scripting language interpreter embedded inside it. [Lua](https://www.lua.org/) (specifically LuaJIT) is famous for being extremely lightweight, fast, and easy to integrate with C.
    2.  **Plugins are Scripts:** Plugins are simple text files, like `my_plugin.lua`.
    3.  **Binding the API:** The server "binds" its internal C functions to the Lua environment. For example, you would create a Lua function `server.teleport_player()` that, when called from a script, executes the `teleport_player()` C function.
    4.  **Event System:** The server "fires" events into the Lua environment. Any script that has registered a function for that event will have its function executed.
        ```lua
        -- In a Lua plugin file
        local function on_player_join(player_id, player_name)
            server.send_player_message(player_id, "Welcome from a Lua script!")
        end

        server.register_event("player_join", on_player_join)
        ```

*   **Pros:**
    *   **Safety:** Errors in a Lua script will not crash the server. The script will fail, but the server will log the error and continue running.
    *   **Ease of Use:** Writing plugins in a high-level language like Lua is vastly easier and more accessible to a wider community than C.
    *   **Hot-Reloading:** You could add a command to reload a plugin's script without restarting the entire server.
*   **Cons:** There is a minor performance overhead compared to native C. However, for most plugin logic (which is event-driven and not running in tight loops), the speed of a Just-In-Time compiler like LuaJIT is more than sufficient.

### Recommendation and Roadmap

For an "Enterprise" version focused on community plugins, the **Embedded Scripting (Lua) approach is superior**. The safety and ease-of-use it provides will foster a healthier and more productive plugin community, which far outweighs the minimal performance cost.

Here is a recommended roadmap:

1.  **Refactor the Core:** Abstract the core server logic (player handling, events, world management) into a clear internal service layer, separating it from the direct protocol-handling code.
2.  **Create an Event Bus:** Implement a robust event-dispatching system within the C code.
3.  **Integrate LuaJIT:** Add the LuaJIT library to the project's build system and learn the basics of embedding it.
4.  **Create the API Bindings:** Write the C "glue" code that exposes the server's C functions and the event bus to the Lua environment. This is the most significant part of the work.
5.  **Write Sample Plugins:** Create a few simple plugins in Lua (e.g., for `/sethome` and `/home` commands) to test and refine the API.
6.  **Document the API:** Write clear documentation for the community on how to create plugins using the Lua API.
