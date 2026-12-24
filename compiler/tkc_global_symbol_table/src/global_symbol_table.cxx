#include "tkc_global_symbol_table/global_symbol_table.hxx"
#include "tkc_global_symbol_table/types.hxx"

#include <algorithm>

void global_symbol_table_methods::add_object(object obj) {
auto it =
     objects.find(obj.id);

if(it != objects.end()) {
    return;
}

objects.emplace(obj.id, obj);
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

