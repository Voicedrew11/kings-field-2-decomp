#ifndef BOOL_H
#define BOOL_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/* Preserve the retail integer representation while checking Boolean writes. */
#if MODERN_TYPES
template <typename Storage>
    requires (__is_integral(Storage))
class BoolStorage {
public:
    BoolStorage() = default;
    constexpr BoolStorage(bool value) : value_(static_cast<Storage>(value)) {}

    template <typename Other>
    constexpr BoolStorage(BoolStorage<Other> value)
        : BoolStorage(static_cast<bool>(value)) {}

    template <typename Value>
        requires (!__is_same(Value, bool))
    BoolStorage(Value) = delete;

    constexpr operator bool() const { return value_ != 0; }

    constexpr BoolStorage& operator=(bool value)
    {
        value_ = static_cast<Storage>(value);
        return *this;
    }

    template <typename Other>
    constexpr BoolStorage& operator=(BoolStorage<Other> value)
    {
        return *this = static_cast<bool>(value);
    }

    template <typename Value>
        requires (!__is_same(Value, bool))
    BoolStorage& operator=(Value) = delete;

private:
    Storage value_;
};

typedef BoolStorage<int> Bool;
typedef BoolStorage<s32> Bool32;
typedef BoolStorage<u32> BoolU32;
typedef BoolStorage<u8> Bool8;
typedef BoolStorage<u16> Bool16;
typedef BoolStorage<s16> BoolS16;
#define FALSE false
#define TRUE true
#else
/* int and long are distinct source types even though both use an O32 word. */
typedef int Bool;
typedef s32 Bool32;
typedef u32 BoolU32;
typedef u8 Bool8;
typedef u16 Bool16;
/* Retail loads some halfword flags with lh; keep that signedness. */
typedef s16 BoolS16;
#define FALSE 0
#define TRUE 1
#endif

typedef Bool8 b8;
typedef Bool16 b16;
typedef Bool32 b32;

#endif
