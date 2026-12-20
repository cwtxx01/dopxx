/******************************************
 * @file        dopxx.hpp
 * @brief
 * @author      cwtxx
 * @date        26-12-20
 ******************************************/
#ifndef DOPXX_DOPXX_HPP
#define DOPXX_DOPXX_HPP

#include <array>
#include <concepts>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

namespace dop::detail {
template <typename T>
concept DataLike = std::is_class_v<T> && std::copy_constructible<T> &&
                   std::assignable_from<T&, T>;

template <typename T, typename... Mixins>
constexpr std::size_t mixin_index() {
    constexpr std::array<bool, sizeof...(Mixins)> matches{
        std::is_same_v<T, Mixins>...};

    for (std::size_t i = 0; i < matches.size(); ++i) {
        if (matches[i]) {
            return i;
        }
    }

    return matches.size();
}
}  // namespace dop::detail

namespace dop {
template <detail::DataLike... Mixins>
class DataBlock : private Mixins... {
public:
    DataBlock() = default;

    template <typename... Args>
        requires(sizeof...(Args) == sizeof...(Mixins) &&
                 (std::constructible_from<Mixins, Args> && ...))
    DataBlock(Args&&... args) : Mixins(std::forward<Args>(args))... {}

    DataBlock(const DataBlock&) = default;

    DataBlock(DataBlock&&) noexcept(
        (std::is_nothrow_move_constructible_v<Mixins> && ...)) = default;

    ~DataBlock() = default;

    DataBlock& operator=(const DataBlock&) = default;

    DataBlock& operator=(DataBlock&&) noexcept(
        (std::is_nothrow_move_assignable_v<Mixins> && ...)) = default;

protected:
    template <typename T>
        requires(std::same_as<T, Mixins> || ...)
    T& ref() {
        return static_cast<T&>(*this);
    }

    template <typename T>
        requires(std::same_as<T, Mixins> || ...)
    const T& cref() const {
        return static_cast<const T&>(*this);
    }

    template <detail::DataLike...>
    friend class ReadView;

    template <detail::DataLike...>
    friend class WriteBuff;
};

// 只读视图
template <detail::DataLike... Mixins>
class ReadView {
    const DataBlock<Mixins...>& data_;

public:
    explicit ReadView(const DataBlock<Mixins...>& data) : data_(data) {}

    template <typename T, typename Callable>
        requires(std::same_as<T, Mixins> || ...) &&
                std::is_invocable_v<Callable, const T&>
    auto read_with(Callable&& do_read) const
        -> std::invoke_result_t<Callable, const T&> {
        return std::invoke(std::forward<Callable>(do_read),
                           data_.template cref<T>());
    }
};

// 可写视图或缓冲区
template <detail::DataLike... Mixins>
class WriteBuff {
    DataBlock<Mixins...>& data_;
    std::tuple<std::unique_ptr<Mixins>...> buffs_{};

    template <typename T>
    T& ensure_buff() {
        constexpr std::size_t index = detail::mixin_index<T, Mixins...>();
        auto& ptr = std::get<index>(buffs_);

        if (!ptr) {
            ptr = std::make_unique<T>(data_.template cref<T>());
        }

        return *ptr;
    }

    template <typename T>
    bool commit_component() {
        constexpr std::size_t index = detail::mixin_index<T, Mixins...>();
        auto& ptr = std::get<index>(buffs_);

        if (!ptr) {
            return false;
        }

        data_.template ref<T>() = std::move(*ptr);
        ptr.reset();
        return true;
    }

public:
    explicit WriteBuff(DataBlock<Mixins...>& data) : data_(data) {}

    template <typename T, typename Callable>
        requires(std::same_as<T, Mixins> || ...) &&
                std::is_invocable_v<Callable, T&>
    auto write_with(Callable&& do_write) -> std::invoke_result_t<Callable, T&> {
        return std::invoke(std::forward<Callable>(do_write), ensure_buff<T>());
    }

    template <typename T>
        requires(std::same_as<T, Mixins> || ...)
    bool sync() {
        return commit_component<T>();
    }

    bool sync_all() {
        bool committed = false;
        ((committed = commit_component<Mixins>() || committed), ...);
        return committed;
    }
};

}  // namespace dop

#endif  // DOPXX_DOPXX_HPP