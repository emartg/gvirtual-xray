/**
********************************************************************************
*
*   @file        l_buffer_gl4.vert
*
*   @brief       Vertex shader that computes a L-buffer.
*                see: N. Freud, P. Duvauchelle, J. M. Letang, D. Babot,
*                Fast and robust ray casting algorithms for virtual X-ray
*                imaging, Nuclear Instruments and Methods in Physics Research
*                Section B: Beam Interactions with Materials and Atoms 248 (1)
*                (2006) 175-180.
*
*                F. P. Vidal, M. Garnier, N. Freud, J. M. Letang, and
*                N. W. John. Simulation of X-ray attenuation on the GPU. In
*                Proceedings of Theory and Practice of Computer Graphics 2009,
*                pages 25-32, Cardiff, UK, June 2009. Eurographics Association.
*                Winner of Ken Brodlie Prize for Best Paper.
*                The shader is written in GLSL version 450, and is designed for
*                OpenGL 4.5.
*
*   @version     1.3
*
*   @date        21/02/2020
*
*   @author      Dr Franck P. Vidal
*   @author      Eric Martínez Gamero
*
*   @section     License
*                BSD 3-Clause License.
*
*                For details on use and redistribution please refer
*                to http://opensource.org/licenses/BSD-3-Clause
*
*   @section    Copyright
*               (c) by Dr Franck P. Vidal (franck.p.vidal@fpvidal.net),
*               http://www.fpvidal.net/, Feb 2020, 2020, version 1.0,
*               BSD 3-Clause License
*               (c) 2026-present, Eric Martínez Gamero, Universidad Rey Juan
*               Carlos, all rights reserved, BSD 3-Clause License
*
********************************************************************************
*/


//******************************************************************************
//    OpenGL 4.5
//******************************************************************************
#version 450 core


//******************************************************************************
//    Input
//******************************************************************************
layout (location = 0) in vec3 in_Vertex;
layout (location = 1) in vec3 in_TexCoord;
layout (location = 2) in vec3 in_Normal;


//******************************************************************************
//    Output
//******************************************************************************
layout (location = 0) out TVertexData
{
    vec3 g_in_vertex;
    vec3 g_normal;
} g_output_data;


//******************************************************************************
//    Constants
//******************************************************************************
const bool PERSPECTIVE_PROJECTION = false;
const bool PARALLEL_PROJECTION    = true;


//******************************************************************************
//    Uniform variables
//******************************************************************************
layout(location=0) uniform vec4 g_detector_plane;
layout(location=1) uniform vec3 g_detector_center;
layout(location=2) uniform vec3 g_detector_up_vector;
layout(location=3) uniform vec3 g_detector_right_vector;
layout(location=4) uniform float g_detector_width_in_units_of_length;
layout(location=5) uniform float g_detector_height_in_units_of_length;
layout(location=6) uniform mat4 g_modelling_matrix;
layout(location=7) uniform bool g_projection_type;
layout(location=8) uniform vec3 g_ray_direction;
layout(location=9) uniform vec3 g_source_position;


//-------------
void main(void)
//-------------
{
    // Save incoming vertex
    g_output_data.g_in_vertex = in_Vertex;

    // Save incoming normal vectors
    g_output_data.g_normal = in_Normal;

    // Transform vertex
    vec4 transformed_vertex = g_modelling_matrix * vec4(in_Vertex, 1.0);
    transformed_vertex.xyz /= transformed_vertex.w;
    transformed_vertex.w = 1.0;

    // The position on the detector, relative to its centre and multiplied by gl_Position.w
    vec3 temp_vector;

    // Use parallel beam
    if (g_projection_type == PARALLEL_PROJECTION)
    {
        // Compute the distance between the ray and the detector
        // (using ray tracing between a ray and a plane)
        float distance_intersection_detector = (dot(transformed_vertex.xyz, g_detector_plane.xyz) + g_detector_plane.w) / dot(-g_ray_direction, g_detector_plane.xyz);

        // Find the intersection between the ray and the detector
        vec3 intersection_in_world_coordinates = transformed_vertex.xyz + distance_intersection_detector * g_ray_direction;

        temp_vector = intersection_in_world_coordinates - g_detector_center;
        gl_Position.w = 1.0;
    }
    // Use perspective beam
    else
    {
        vec3 source_to_vertex   = transformed_vertex.xyz - g_source_position;
        vec3 source_to_detector = g_detector_center - g_source_position;

        // The distance of the vertex to the source along the normal of the detector, over the one of the detector.
        // It is positive on the side of the detector, whatever the side that the normal points to. With it in w, the
        // GPU interpolates with perspective inside the triangle, and cuts away what is behind the source
        gl_Position.w = dot(source_to_vertex, g_detector_plane.xyz) / dot(source_to_detector, g_detector_plane.xyz);

        // The intersection between the ray and the detector is source_to_vertex / w from the source. It is not
        // divided here: the GPU does it, after the clipping
        temp_vector = source_to_vertex - gl_Position.w * source_to_detector;
    }

    // Project the intersection on the g_detector_right_vector
    gl_Position.x = dot(g_detector_right_vector, temp_vector);

    // Project the intersection on the g_detector_up_vector
    gl_Position.y = -dot(g_detector_up_vector, temp_vector);

    // Rescale the u, v coordinates
    gl_Position.x /= (g_detector_width_in_units_of_length)  / 2.0;
    gl_Position.y /= (g_detector_height_in_units_of_length) / 2.0;

    // The depth is not used. A small positive value makes the far plane cut the triangles a little in front of the
    // source, so that no vertex is left with w = 0 (a face in the plane of the source). The near plane would not do:
    // it depends on the convention that the application may have set with glClipControl
    gl_Position.z = 0.00001;
}
