#include "tkc_global_object_register/types.hxx"
#include "tkc_global_object_register/global_object_register.hxx"

#include <algorithm>
#include <random>

uint64_t generate_id()
{
    static std::random_device rd;
    static std::mt19937_64 gen(rd());

    return gen();
}

gor::ObjectID GOR::add_object(object obj) {
    uint64_t id = generate_id();
    auto find = objects.find(id);
    
    while(find != objects.end()) {
        id = generate_id();
    }

    auto it = objects.emplace(id, obj);

return id;
}



const std::optional<object> GOR::get_object(gor::ObjectID id) {
    auto it = objects.find(id);

    if (it == objects.end()) {
        return std::nullopt;
    }

    return it->second;
}


bool GOR::find_object(gor::ObjectID id) {
auto it = objects.find(id);

if(it == objects.end()) {
    return false;
}

return true;
}

std::optional<SourceLocation>
GOR::get_location(
    gor::ObjectID id
) const
{
    auto it = objects.find(id);

    if (it == objects.end()) {
        return std::nullopt;
    }

    return it->second.location;
}

