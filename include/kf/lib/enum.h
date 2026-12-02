#pragma once
template <typename Enum, typename Storage>
requires(__is_enum(Enum) && __is_integral(Storage))
class EnumStorage {
public:
EnumStorage() = default;
constexpr EnumStorage(Enum value) : value_(static_cast<Storage>(value))
{
}

constexpr operator Enum() const
{
    return static_cast<Enum>(value_);
}

constexpr Storage encoded_value() const
{
    return value_;
}

constexpr EnumStorage& operator=(Enum value)
{
    value_ = static_cast<Storage>(value);
    return *this;
}

private:
Storage value_;
};

template <typename Enum, typename Left, typename Right>
constexpr bool operator==(EnumStorage<Enum, Left> lhs, EnumStorage<Enum, Right> rhs)
{
    return lhs.encoded_value() == rhs.encoded_value();
}

template <typename Enum, typename Integer>
requires(__is_enum(Enum) && __is_integral(Integer))
constexpr Enum enum_decode(Integer value)
{
    return static_cast<Enum>(value);
}

template <typename Integer, typename Enum>
requires(__is_integral(Integer) && __is_enum(Enum))
constexpr Integer enum_encode(Enum value)
{
    return static_cast<Integer>(value);
}

template <typename Integer, typename Enum, typename Storage>
requires(__is_enum(Enum) && __is_integral(Integer))
constexpr Integer enum_encode(EnumStorage<Enum, Storage> value)
{
    return static_cast<Integer>(value.encoded_value());
}

template <typename Enum>
requires(__is_enum(Enum))
constexpr __underlying_type(Enum) enum_value(Enum value)
{
    return static_cast<__underlying_type(Enum)>(value);
}

template <typename Enum, typename Storage>
constexpr Storage enum_value(EnumStorage<Enum, Storage> value)
{
    return value.encoded_value();
}
