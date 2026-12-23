#pragma once

#include "tkc_global_symbol_table/types.hxx"
#include "tkc_frontend/common/sourcepos.hxx"

#include <map>
#include <optional>
#include <cstdint>

// GST - Global Symbol Table
namespace gst {
    using ObjectID = uint64_t;
};

struct object {
    gst::ObjectID id;
    types type;
    SourceLocation location; 
};

class global_symbol_table_methods {
    private:
    std::map<gst::ObjectID, object> objects;

    public:
    void add_object(object obj);
    bool find_object(gst::ObjectID id); // If return true, object has in objects
    const std::optional<object> get_object(gst::ObjectID id);
};
