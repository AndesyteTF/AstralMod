#pragma once

#include "util/json.hpp"

namespace configs
{
    inline constexpr usize max_configs{ 32 };
    // Synthetic inventories and the expanding visual profiles can legitimately
    // exceed the old 256 KiB ceiling. This is still a bounded corruption guard,
    // not a target size; custom material definitions live in separate files.
    inline constexpr usize max_bytes{ 512 * 1024 };

    enum class action : u8
    {
        list,
        load,
        save,
        remove,
        activate,
        _COUNT,
    };

    bool               valid_name( string_view name );
    bool               data_folder( wchar_t ( &path )[ 1024 ] );
    bool               read_visuals( const char *name, atl::vector< char > &output );
    bool               write_visuals( const char *name, string_view input );
    bool               list_visuals( atl::vector< char > &output );
    bool               transfer( action operation, const char *name, string_view input, atl::vector< char > &output );
    void               startup( );
    bool               request( action operation, string_view name );
    bool               poll( bool &loaded );
    const char *const *names( );
    usize              count( );
    bool               has_name( usize index );
    usize              loaded_index( );
    const char        *loaded_name( );
} // namespace configs
