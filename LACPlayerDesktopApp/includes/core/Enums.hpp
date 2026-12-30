#ifndef ENUMS_HPP
#define ENUMS_HPP

#include <cstdint>

enum class PageIndex : std::uint8_t {
    Register,
    Login,
    Home,
};

enum class CategoryIndex : std::uint8_t {
    Home,
    Movies,
    Series,
    Music,
    Podcasts,
    Extensions,
    Settings,
    Profile,
};

#endif
