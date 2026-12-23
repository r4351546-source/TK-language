#pragma once

#include "tkc_global_symbol_table/types.hxx"
#include "tkc_frontend/common/sourcepos.hxx"

#include <vector>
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
    std::vector<object> objects;

    public:
    object get_object(gst::ObjectID id);
    void add_object(gst::ObjectID id);
};
