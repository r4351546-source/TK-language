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

gst::ObjectID global_symbol_table_methods::add_object(object obj) {
    uint64_t id = generate_id();
    auto find = objects.find(id);
    
    while(find != objects.end()) {
        id = generate_id();
    }

    auto it = objects.emplace(id, obj);

return id;
}



const std::optional<object> global_symbol_table_methods::get_object(gst::ObjectID id) {
    auto it = objects.find(id);

    if (it == objects.end()) {
        return std::nullopt;
    }

    return it->second;
}


bool global_symbol_table_methods::find_object(gst::ObjectID id) {
auto it = objects.find(id);

if(it == objects.end()) {
    return false;
}

return true;
}

std::optional<SourceLocation>
global_symbol_table_methods::get_location(
    gst::ObjectID id
) const
{
    auto it = objects.find(id);

    if (it == objects.end()) {
        return std::nullopt;
    }

    return it->second.location;
}

