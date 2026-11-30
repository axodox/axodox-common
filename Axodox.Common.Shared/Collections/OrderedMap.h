#pragma once
#include "common_includes.h"

namespace Axodox::Collections
{
  //A hash map which iterates its items in the order they were inserted. It follows the interface of std::unordered_map,
  //and all its operations are constant time, but erasing is costlier than in std::unordered_map. Like with std::map,
  //iterators and references stay valid until their own item is erased.
  //
  //The items are stored in a list, which keeps their order, and are found through a hash set of their positions in the list,
  //which hashes the key in the item, so the keys are not stored twice. Like with std::unordered_map, lookups accept any
  //type the key can be compared with when both THash and TKeyEqual are transparent.
  template<typename TKey, typename TValue, typename THash = std::hash<TKey>, typename TKeyEqual = std::equal_to<TKey>>
  class ordered_map
  {
  public:
    using key_type = TKey;
    using mapped_type = TValue;
    using value_type = std::pair<const TKey, TValue>;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using hasher = THash;
    using key_equal = TKeyEqual;
    using reference = value_type&;
    using const_reference = const value_type&;
    using pointer = value_type*;
    using const_pointer = const value_type*;

  private:
    using item_list = std::list<value_type>;

    template<typename T>
    static constexpr bool is_transparent_v = requires { typename T::is_transparent; };

    static constexpr bool is_lookup_transparent = is_transparent_v<THash> && is_transparent_v<TKeyEqual>;

  public:
    using iterator = typename item_list::iterator;
    using const_iterator = typename item_list::const_iterator;
    using reverse_iterator = typename item_list::reverse_iterator;
    using const_reverse_iterator = typename item_list::const_reverse_iterator;

  private:
    struct index_hasher
    {
      using is_transparent = void;

      THash hash;

      size_t operator()(const iterator& item) const
      {
        return hash(item->first);
      }

      template<typename TLookup>
        requires (!std::same_as<TLookup, iterator>)
      size_t operator()(const TLookup& key) const
      {
        return hash(key);
      }
    };

    struct index_equal
    {
      using is_transparent = void;

      TKeyEqual equal;

      bool operator()(const iterator& a, const iterator& b) const
      {
        return equal(a->first, b->first);
      }

      template<typename TLookup>
        requires (!std::same_as<TLookup, iterator>)
      bool operator()(const TLookup& key, const iterator& item) const
      {
        return equal(key, item->first);
      }

      template<typename TLookup>
        requires (!std::same_as<TLookup, iterator>)
      bool operator()(const iterator& item, const TLookup& key) const
      {
        return equal(item->first, key);
      }
    };

    using item_index = std::unordered_set<iterator, index_hasher, index_equal>;

  public:
    ordered_map() = default;

    explicit ordered_map(size_type bucketCount, const THash& hash = THash(), const TKeyEqual& equal = TKeyEqual()) :
      _index(bucketCount, index_hasher{ hash }, index_equal{ equal })
    { }

    template<std::input_iterator TIterator>
    ordered_map(TIterator first, TIterator last)
    {
      insert(first, last);
    }

    ordered_map(std::initializer_list<value_type> items)
    {
      insert(items);
    }

    //The positions in the index point into the list of the other map, so the index is built anew
    ordered_map(const ordered_map& other) :
      _items(other._items),
      _index(other._index.bucket_count(), other._index.hash_function(), other._index.key_eq())
    {
      for (auto it = _items.begin(); it != _items.end(); ++it)
      {
        _index.insert(it);
      }
    }

    //Moving a list keeps its iterators valid, so the index moves along
    ordered_map(ordered_map&&) = default;

    ordered_map& operator=(const ordered_map& other)
    {
      if (this != &other)
      {
        ordered_map copy{ other };
        swap(copy);
      }
      return *this;
    }

    ordered_map& operator=(ordered_map&&) = default;

    ordered_map& operator=(std::initializer_list<value_type> items)
    {
      clear();
      insert(items);
      return *this;
    }

    iterator begin() noexcept { return _items.begin(); }
    const_iterator begin() const noexcept { return _items.begin(); }
    const_iterator cbegin() const noexcept { return _items.cbegin(); }

    iterator end() noexcept { return _items.end(); }
    const_iterator end() const noexcept { return _items.end(); }
    const_iterator cend() const noexcept { return _items.cend(); }

    reverse_iterator rbegin() noexcept { return _items.rbegin(); }
    const_reverse_iterator rbegin() const noexcept { return _items.rbegin(); }
    const_reverse_iterator crbegin() const noexcept { return _items.crbegin(); }

    reverse_iterator rend() noexcept { return _items.rend(); }
    const_reverse_iterator rend() const noexcept { return _items.rend(); }
    const_reverse_iterator crend() const noexcept { return _items.crend(); }

    [[nodiscard]] bool empty() const noexcept
    {
      return _items.empty();
    }

    size_type size() const noexcept
    {
      return _items.size();
    }

    void clear() noexcept
    {
      _index.clear();
      _items.clear();
    }

    void reserve(size_type count)
    {
      _index.reserve(count);
    }

    std::pair<iterator, bool> insert(const value_type& value)
    {
      return emplace(value);
    }

    std::pair<iterator, bool> insert(value_type&& value)
    {
      return emplace(std::move(value));
    }

    template<std::input_iterator TIterator>
    void insert(TIterator first, TIterator last)
    {
      for (; first != last; ++first)
      {
        emplace(*first);
      }
    }

    void insert(std::initializer_list<value_type> items)
    {
      insert(items.begin(), items.end());
    }

    template<typename TMapped>
    std::pair<iterator, bool> insert_or_assign(const TKey& key, TMapped&& value)
    {
      auto result = try_emplace(key, std::forward<TMapped>(value));
      if (!result.second) result.first->second = std::forward<TMapped>(value);
      return result;
    }

    template<typename TMapped>
    std::pair<iterator, bool> insert_or_assign(TKey&& key, TMapped&& value)
    {
      auto result = try_emplace(std::move(key), std::forward<TMapped>(value));
      if (!result.second) result.first->second = std::forward<TMapped>(value);
      return result;
    }

    //The key is only known once the item is constructed, so it is constructed apart and moved over if its key is new
    template<typename... TArgs>
    std::pair<iterator, bool> emplace(TArgs&&... args)
    {
      item_list item;
      item.emplace_back(std::forward<TArgs>(args)...);

      auto it = _index.find(item.front().first);
      if (it != _index.end()) return { *it, false };

      _items.splice(_items.end(), item);
      return { add_to_index(std::prev(_items.end())), true };
    }

    template<typename... TArgs>
    std::pair<iterator, bool> try_emplace(const TKey& key, TArgs&&... args)
    {
      auto it = _index.find(key);
      if (it != _index.end()) return { *it, false };

      _items.emplace_back(std::piecewise_construct, std::forward_as_tuple(key), std::forward_as_tuple(std::forward<TArgs>(args)...));
      return { add_to_index(std::prev(_items.end())), true };
    }

    template<typename... TArgs>
    std::pair<iterator, bool> try_emplace(TKey&& key, TArgs&&... args)
    {
      auto it = _index.find(key);
      if (it != _index.end()) return { *it, false };

      _items.emplace_back(std::piecewise_construct, std::forward_as_tuple(std::move(key)), std::forward_as_tuple(std::forward<TArgs>(args)...));
      return { add_to_index(std::prev(_items.end())), true };
    }

    iterator erase(const_iterator position)
    {
      _index.erase(_index.find(position->first));
      return _items.erase(position);
    }

    iterator erase(iterator position)
    {
      return erase(const_iterator{ position });
    }

    iterator erase(const_iterator first, const_iterator last)
    {
      while (first != last)
      {
        first = erase(first);
      }
      return _items.erase(last, last);
    }

    size_type erase(const TKey& key)
    {
      auto it = _index.find(key);
      if (it == _index.end()) return 0;

      auto item = *it;
      _index.erase(it);
      _items.erase(item);
      return 1;
    }

    void swap(ordered_map& other) noexcept
    {
      _items.swap(other._items);
      _index.swap(other._index);
    }

    TValue& at(const TKey& key)
    {
      auto it = find(key);
      if (it == end()) throw std::out_of_range("The key is not in the map.");
      return it->second;
    }

    const TValue& at(const TKey& key) const
    {
      auto it = find(key);
      if (it == end()) throw std::out_of_range("The key is not in the map.");
      return it->second;
    }

    TValue& operator[](const TKey& key)
    {
      return try_emplace(key).first->second;
    }

    TValue& operator[](TKey&& key)
    {
      return try_emplace(std::move(key)).first->second;
    }

    iterator find(const TKey& key)
    {
      auto it = _index.find(key);
      return it != _index.end() ? *it : _items.end();
    }

    const_iterator find(const TKey& key) const
    {
      auto it = _index.find(key);
      return it != _index.end() ? const_iterator{ *it } : _items.end();
    }

    template<typename TLookup>
      requires is_lookup_transparent
    iterator find(const TLookup& key)
    {
      auto it = _index.find(key);
      return it != _index.end() ? *it : _items.end();
    }

    template<typename TLookup>
      requires is_lookup_transparent
    const_iterator find(const TLookup& key) const
    {
      auto it = _index.find(key);
      return it != _index.end() ? const_iterator{ *it } : _items.end();
    }

    size_type count(const TKey& key) const
    {
      return _index.contains(key) ? 1 : 0;
    }

    template<typename TLookup>
      requires is_lookup_transparent
    size_type count(const TLookup& key) const
    {
      return _index.contains(key) ? 1 : 0;
    }

    bool contains(const TKey& key) const
    {
      return _index.contains(key);
    }

    template<typename TLookup>
      requires is_lookup_transparent
    bool contains(const TLookup& key) const
    {
      return _index.contains(key);
    }

    hasher hash_function() const
    {
      return _index.hash_function().hash;
    }

    key_equal key_eq() const
    {
      return _index.key_eq().equal;
    }

    //Like std::unordered_map, maps are equal when they hold the same items, regardless of their order
    bool operator==(const ordered_map& other) const
    {
      if (size() != other.size()) return false;

      for (auto& [key, value] : _items)
      {
        auto it = other.find(key);
        if (it == other.end() || !(it->second == value)) return false;
      }

      return true;
    }

  private:
    item_list _items;
    item_index _index;

    iterator add_to_index(iterator item)
    {
      try
      {
        _index.insert(item);
      }
      catch (...)
      {
        _items.erase(item);
        throw;
      }

      return item;
    }
  };

  template<typename TKey, typename TValue, typename THash, typename TKeyEqual>
  void swap(ordered_map<TKey, TValue, THash, TKeyEqual>& a, ordered_map<TKey, TValue, THash, TKeyEqual>& b) noexcept
  {
    a.swap(b);
  }
}
