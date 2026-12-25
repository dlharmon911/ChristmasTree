#include "c_common.h"

void c_mesh_draw(const c_mesh_t* mesh)
{
    if (NULL == mesh)
    {
        return;
    }
        
    al_draw_indexed_buffer(mesh->m_vertex_buffer, NULL, mesh->m_index_buffer, 0, mesh->m_index_count, ALLEGRO_PRIM_TRIANGLE_LIST);
}
