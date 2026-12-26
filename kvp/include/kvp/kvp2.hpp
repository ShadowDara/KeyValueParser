// Newer KeyValue Parser with Templates
//
// LICENSE: MIT Shadowdara 2026
// DO NOT REMOVE THIS INFO
//

#pragma once

#include <concepts>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>

#include <kvp/kvp.hpp>


// Namespace for the Template Based Version
namespace KeyValueParser2
{

    // --- Thin template-based store ---
    template <typename StoreType = std::unordered_map<std::string, std::string>>
    class KeyValueStore
    {
        StoreType data;

      public:
        KeyValueStore() = default;
        KeyValueStore(const StoreType &init) : data(init) {}

        // Funtion to set a Value
        void set(const std::string &key, const std::string &value)
        {
            data[key] = value;
        }

        // Function to get a Value
        std::optional<std::string> get(const std::string &key) const
        {
            typename StoreType::const_iterator it = data.find(key);
            if (it != data.end())
                return it->second;
            return std::nullopt;
        }

        // Function to delete a Value
        void erase(const std::string &key) { data.erase(key); }

        // Function to check if an entry in contained
        bool contains(const std::string &key) const
        {
            return data.find(key) != data.end();
        }

        const StoreType &get_data() const { return data; }

        auto begin() { return data.begin(); }
        auto end() { return data.end(); }

        auto begin() const { return data.begin(); }
        auto end() const { return data.end(); }
    };

    // Everything that behaves like a KeyValueStore. This keeps the store
    // functions from catching calls meant for the string functions.
    template <typename T>
    concept EditableStore = requires(T &store, const std::string &s) {
        store.set(s, s);
        store.erase(s);
        { store.contains(s) } -> std::convertible_to<bool>;
    };

    namespace detail
    {
        // Trims spaces, tabs and the '\r' of Windows line endings
        inline std::string_view trim(std::string_view sv)
        {
            const std::size_t start = sv.find_first_not_of(" \t\r");
            if (start == std::string_view::npos)
                return {};
            const std::size_t end = sv.find_last_not_of(" \t\r");
            return sv.substr(start, end - start + 1);
        }

        // True if the line is an entry (not a comment) with the given key
        inline bool has_key(std::string_view line, std::string_view key)
        {
            line = trim(line);
            if (line.empty() || line.front() == '#')
                return false;
            const std::size_t pos = line.find('=');
            return pos != std::string_view::npos &&
                   trim(line.substr(0, pos)) == trim(key);
        }
    } // namespace detail

    // --- Parser functions ---
    // Duplicate keys: the first value wins, a warning is printed
    template <typename StoreType = std::unordered_map<std::string, std::string>>
    KeyValueStore<StoreType> parse_kvp2(const std::string &input)
    {
        KeyValueStore<StoreType> store;
        std::stringstream ss(input);
        std::string line;

        while (std::getline(ss, line))
        {
            const std::string_view view = detail::trim(line);
            if (view.empty() || view.front() == '#')
                continue;

            const std::size_t pos = view.find('=');
            if (pos == std::string_view::npos)
                continue;

            const std::string key(detail::trim(view.substr(0, pos)));
            if (key.empty())
                continue;

            if (store.contains(key))
            {
                std::cerr << "Duplicate key found: " << key << "\n";
                continue;
            }
            store.set(key, std::string(detail::trim(view.substr(pos + 1))));
        }
        return store;
    }

    // Function to merge 2 Maps together
    // the 2nd Map will overwrite the first one when entries are already
    // existing. Works with KeyValueStore and normal maps.
    template <typename StoreType>
    void merge_maps(StoreType &target, const StoreType &other)
    {
        for (const auto &[key, value] : other)
        {
            if constexpr (EditableStore<StoreType>)
                target.set(key, value);
            else
                target[key] = value;
        }
    }

    // --- Writer functions operating on store ---
    template <EditableStore StoreType>
    void append_entry(StoreType &store, const std::string &key,
                      const std::string &value)
    {
        if (store.contains(key))
            std::cerr << "Entry already exists!: " << key << " Value: " << value
                      << "\n";
        else
            store.set(key, value);
    }

    template <EditableStore StoreType>
    void overwrite_entry(StoreType &store, const std::string &key,
                         const std::string &value)
    {
        if (store.contains(key))
            store.set(key, value);
        else
            std::cerr << "Entry does not exist!: " << key << "\n";
    }

    template <EditableStore StoreType>
    void delete_entry(StoreType &store, const std::string &key)
    {
        if (store.contains(key))
            store.erase(key);
        else
            std::cerr << "Entry does not exist!: " << key << "\n";
    }

    // --- Writer functions operating on strings ---
    // Does not check whether the key already exists
    inline std::string append_entry(const std::string &key,
                                    const std::string &value,
                                    const std::string &input)
    {
        std::string output = input;
        if (!output.empty() && output.back() != '\n')
            output += '\n';
        return output + key + "=" + value + "\n";
    }

    inline std::string overwrite_entry(const std::string &key,
                                       const std::string &value,
                                       const std::string &input)
    {
        std::stringstream ss(input);
        std::string line;
        std::string output;
        bool replaced = false;

        while (std::getline(ss, line))
        {
            if (detail::has_key(line, key))
            {
                const bool crlf = line.ends_with('\r');
                line = key + "=" + value + (crlf ? "\r" : "");
                replaced = true;
            }
            output += line + "\n";
        }

        if (!replaced)
            output += key + "=" + value + "\n";
        return output;
    }

    inline std::string delete_entry(const std::string &key,
                                    const std::string &input)
    {
        std::stringstream ss(input);
        std::string line;
        std::string output;

        while (std::getline(ss, line))
        {
            if (!detail::has_key(line, key))
                output += line + "\n";
        }

        return output;
    }

} // namespace KeyValueParser2
