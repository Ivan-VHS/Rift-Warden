#include "rift_warden/visual_mesh.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define RW_VISUAL_DEFAULT_MATERIAL "default"
#define RW_VISUAL_DEFAULT_GROUP "default"
#define RW_VISUAL_DEFAULT_COLOR UINT32_C(0xff808080)

static int name_length_valid(const char *name)
{
    size_t length;
    if (name == NULL) return 0;
    length = strlen(name);
    return length > 0u && length < RW_VISUAL_NAME_CAPACITY;
}

static int copy_name(char destination[RW_VISUAL_NAME_CAPACITY], const char *source)
{
    size_t length;
    if (!name_length_valid(source)) return 0;
    length = strlen(source);
    memcpy(destination, source, length + 1u);
    return 1;
}

int rw_visual_material_index(const RwVisualMesh *mesh, const char *name)
{
    uint16_t index;
    if (mesh == NULL || name == NULL) return -1;
    for (index = 0u; index < mesh->material_count; ++index) {
        if (strcmp(mesh->materials[index].name, name) == 0) return (int)index;
    }
    return -1;
}

int rw_visual_group_index(const RwVisualMesh *mesh, const char *name)
{
    uint16_t index;
    if (mesh == NULL || name == NULL) return -1;
    for (index = 0u; index < mesh->group_count; ++index) {
        if (strcmp(mesh->groups[index], name) == 0) return (int)index;
    }
    return -1;
}

static RwVisualStatus intern_material(
    RwVisualMesh *mesh,
    const char *name,
    uint16_t *out_index)
{
    int existing;
    RwVisualMaterial *material;
    if (mesh == NULL || name == NULL || out_index == NULL ||
        !name_length_valid(name)) return RW_VISUAL_MALFORMED;

    existing = rw_visual_material_index(mesh, name);
    if (existing >= 0) {
        *out_index = (uint16_t)existing;
        return RW_VISUAL_OK;
    }
    if (mesh->material_count >= RW_VISUAL_MAX_MATERIALS)
        return RW_VISUAL_CAPACITY_EXCEEDED;

    material = &mesh->materials[mesh->material_count];
    memset(material, 0, sizeof(*material));
    if (!copy_name(material->name, name)) return RW_VISUAL_MALFORMED;
    material->color_argb = RW_VISUAL_DEFAULT_COLOR;
    *out_index = mesh->material_count++;
    return RW_VISUAL_OK;
}

static RwVisualStatus intern_group(
    RwVisualMesh *mesh,
    const char *name,
    uint16_t *out_index)
{
    int existing;
    if (mesh == NULL || name == NULL || out_index == NULL ||
        !name_length_valid(name)) return RW_VISUAL_MALFORMED;

    existing = rw_visual_group_index(mesh, name);
    if (existing >= 0) {
        *out_index = (uint16_t)existing;
        return RW_VISUAL_OK;
    }
    if (mesh->group_count >= RW_VISUAL_MAX_GROUPS)
        return RW_VISUAL_CAPACITY_EXCEEDED;
    if (!copy_name(mesh->groups[mesh->group_count], name))
        return RW_VISUAL_MALFORMED;
    *out_index = mesh->group_count++;
    return RW_VISUAL_OK;
}

static size_t split_words(char *line, char **words, size_t capacity, int *overflow)
{
    char *cursor = line;
    size_t count = 0u;
    *overflow = 0;

    while (*cursor != '\0') {
        while (*cursor != '\0' && isspace((unsigned char)*cursor)) ++cursor;
        if (*cursor == '\0' || *cursor == '#') break;
        if (count >= capacity) {
            *overflow = 1;
            return count;
        }
        words[count++] = cursor;
        while (*cursor != '\0' && !isspace((unsigned char)*cursor) &&
               *cursor != '#') ++cursor;
        if (*cursor == '#') {
            *cursor = '\0';
            break;
        }
        if (*cursor != '\0') *cursor++ = '\0';
    }
    return count;
}

static RwVisualStatus next_line(
    const char *text,
    size_t text_length,
    size_t *offset,
    char line[RW_VISUAL_LINE_CAPACITY],
    int *has_line)
{
    size_t start;
    size_t length;
    if (*offset >= text_length) {
        *has_line = 0;
        return RW_VISUAL_OK;
    }

    start = *offset;
    while (*offset < text_length && text[*offset] != '\n') ++(*offset);
    length = *offset - start;
    if (*offset < text_length) ++(*offset);
    if (length > 0u && text[start + length - 1u] == '\r') --length;
    if (length >= RW_VISUAL_LINE_CAPACITY) return RW_VISUAL_CAPACITY_EXCEEDED;

    memcpy(line, text + start, length);
    line[length] = '\0';
    *has_line = 1;
    return RW_VISUAL_OK;
}

static int parse_float(const char *token, float *out_value)
{
    char *end;
    float value;
    if (token == NULL || out_value == NULL || token[0] == '\0') return 0;
    errno = 0;
    value = strtof(token, &end);
    if (errno == ERANGE || end == token || *end != '\0' || !isfinite(value))
        return 0;
    *out_value = value;
    return 1;
}

static int parse_face_index(
    char *token,
    uint32_t vertex_count,
    uint32_t *out_index)
{
    char *slash;
    char *end;
    long raw_index;
    long resolved;
    if (token == NULL || out_index == NULL || token[0] == '\0') return 0;

    slash = strchr(token, '/');
    if (slash != NULL) *slash = '\0';
    errno = 0;
    raw_index = strtol(token, &end, 10);
    if (errno == ERANGE || end == token || *end != '\0' || raw_index == 0)
        return 0;

    if (raw_index > 0) resolved = raw_index - 1;
    else resolved = (long)vertex_count + raw_index;
    if (resolved < 0 || (unsigned long)resolved >= (unsigned long)vertex_count)
        return 0;
    *out_index = (uint32_t)resolved;
    return 1;
}

static RwVisualStatus append_triangle(
    RwVisualMesh *mesh,
    uint32_t a,
    uint32_t b,
    uint32_t c,
    uint16_t material_index,
    uint16_t group_index)
{
    RwVisualTriangle *triangle;
    if (mesh->triangle_count >= RW_VISUAL_MAX_TRIANGLES)
        return RW_VISUAL_CAPACITY_EXCEEDED;
    triangle = &mesh->triangles[mesh->triangle_count++];
    triangle->vertex[0] = a;
    triangle->vertex[1] = b;
    triangle->vertex[2] = c;
    triangle->material_index = material_index;
    triangle->group_index = group_index;
    return RW_VISUAL_OK;
}

static void init_mesh(RwVisualMesh *mesh)
{
    uint16_t ignored;
    memset(mesh, 0, sizeof(*mesh));
    (void)intern_material(mesh, RW_VISUAL_DEFAULT_MATERIAL, &ignored);
    (void)intern_group(mesh, RW_VISUAL_DEFAULT_GROUP, &ignored);
}

RwVisualStatus rw_obj_load_memory(
    RwVisualMesh *mesh,
    const char *text,
    size_t text_length)
{
    RwVisualMesh staged;
    size_t offset = 0u;
    uint16_t current_material = 0u;
    uint16_t current_group = 0u;

    if (mesh == NULL || text == NULL || text_length == 0u)
        return RW_VISUAL_INVALID_ARGUMENT;

    init_mesh(&staged);
    while (offset < text_length) {
        char line[RW_VISUAL_LINE_CAPACITY];
        char *words[RW_VISUAL_MAX_FACE_VERTICES + 4u];
        size_t word_count;
        int has_line;
        int overflow;
        RwVisualStatus status = next_line(text, text_length, &offset, line, &has_line);
        if (status != RW_VISUAL_OK) return status;
        if (has_line == 0) break;
        word_count = split_words(line, words,
            sizeof(words) / sizeof(words[0]), &overflow);
        if (overflow != 0) return RW_VISUAL_CAPACITY_EXCEEDED;
        if (word_count == 0u) continue;

        if (strcmp(words[0], "v") == 0) {
            RwVisualVec3 vertex;
            if (word_count != 4u) return RW_VISUAL_MALFORMED;
            if (!parse_float(words[1], &vertex.x) ||
                !parse_float(words[2], &vertex.y) ||
                !parse_float(words[3], &vertex.z)) return RW_VISUAL_MALFORMED;
            if (staged.vertex_count >= RW_VISUAL_MAX_VERTICES)
                return RW_VISUAL_CAPACITY_EXCEEDED;
            staged.vertices[staged.vertex_count++] = vertex;
        } else if (strcmp(words[0], "usemtl") == 0) {
            if (word_count != 2u) return RW_VISUAL_MALFORMED;
            status = intern_material(&staged, words[1], &current_material);
            if (status != RW_VISUAL_OK) return status;
        } else if (strcmp(words[0], "g") == 0 || strcmp(words[0], "o") == 0) {
            const char *name = word_count >= 2u ? words[1] : RW_VISUAL_DEFAULT_GROUP;
            status = intern_group(&staged, name, &current_group);
            if (status != RW_VISUAL_OK) return status;
        } else if (strcmp(words[0], "f") == 0) {
            uint32_t face[RW_VISUAL_MAX_FACE_VERTICES];
            size_t face_count = word_count - 1u;
            size_t index;
            if (face_count < 3u) return RW_VISUAL_MALFORMED;
            if (face_count > RW_VISUAL_MAX_FACE_VERTICES)
                return RW_VISUAL_CAPACITY_EXCEEDED;
            for (index = 0u; index < face_count; ++index) {
                if (!parse_face_index(words[index + 1u],
                                      staged.vertex_count, &face[index]))
                    return RW_VISUAL_MALFORMED;
            }
            for (index = 1u; index + 1u < face_count; ++index) {
                status = append_triangle(&staged, face[0], face[index],
                    face[index + 1u], current_material, current_group);
                if (status != RW_VISUAL_OK) return status;
            }
        }
        /* mtllib, vt, vn, smoothing and unknown comment directives are ignored. */
    }

    if (rw_visual_mesh_validate(&staged) != RW_VISUAL_OK)
        return RW_VISUAL_INCONSISTENT;
    *mesh = staged;
    return RW_VISUAL_OK;
}

static uint8_t color_channel(float value)
{
    float scaled = value * 255.0f + 0.5f;
    if (scaled < 0.0f) scaled = 0.0f;
    if (scaled > 255.0f) scaled = 255.0f;
    return (uint8_t)scaled;
}

RwVisualStatus rw_mtl_load_memory(
    RwVisualMesh *mesh,
    const char *text,
    size_t text_length)
{
    size_t offset = 0u;
    int current_material = -1;
    if (mesh == NULL || text == NULL || text_length == 0u)
        return RW_VISUAL_INVALID_ARGUMENT;

    while (offset < text_length) {
        char line[RW_VISUAL_LINE_CAPACITY];
        char *words[8];
        size_t word_count;
        int has_line;
        int overflow;
        RwVisualStatus status = next_line(text, text_length, &offset, line, &has_line);
        if (status != RW_VISUAL_OK) return status;
        if (has_line == 0) break;
        word_count = split_words(line, words, sizeof(words) / sizeof(words[0]), &overflow);
        if (overflow != 0) return RW_VISUAL_CAPACITY_EXCEEDED;
        if (word_count == 0u) continue;

        if (strcmp(words[0], "newmtl") == 0) {
            uint16_t material_index;
            if (word_count != 2u) return RW_VISUAL_MALFORMED;
            status = intern_material(mesh, words[1], &material_index);
            if (status != RW_VISUAL_OK) return status;
            current_material = (int)material_index;
        } else if (strcmp(words[0], "Kd") == 0 && current_material >= 0) {
            float red, green, blue;
            RwVisualMaterial *material;
            if (word_count != 4u ||
                !parse_float(words[1], &red) ||
                !parse_float(words[2], &green) ||
                !parse_float(words[3], &blue)) return RW_VISUAL_MALFORMED;
            material = &mesh->materials[current_material];
            material->color_argb = UINT32_C(0xff000000) |
                ((uint32_t)color_channel(red) << 16u) |
                ((uint32_t)color_channel(green) << 8u) |
                (uint32_t)color_channel(blue);
        } else if (strcmp(words[0], "Ns") == 0 && current_material >= 0) {
            float shine;
            if (word_count != 2u || !parse_float(words[1], &shine))
                return RW_VISUAL_MALFORMED;
            if (shine < 0.0f) shine = 0.0f;
            if (shine > 65535.0f) shine = 65535.0f;
            mesh->materials[current_material].shininess = (uint16_t)shine;
        }
    }
    return rw_visual_mesh_validate(mesh);
}

RwVisualStatus rw_visual_material_set_color(
    RwVisualMesh *mesh,
    const char *name,
    uint32_t color_argb)
{
    int index;
    if (mesh == NULL || name == NULL) return RW_VISUAL_INVALID_ARGUMENT;
    index = rw_visual_material_index(mesh, name);
    if (index < 0) return RW_VISUAL_INVALID_ARGUMENT;
    mesh->materials[index].color_argb = color_argb;
    return RW_VISUAL_OK;
}

RwVisualStatus rw_visual_mesh_validate(const RwVisualMesh *mesh)
{
    uint32_t index;
    if (mesh == NULL || mesh->vertex_count > RW_VISUAL_MAX_VERTICES ||
        mesh->triangle_count > RW_VISUAL_MAX_TRIANGLES ||
        mesh->material_count == 0u || mesh->material_count > RW_VISUAL_MAX_MATERIALS ||
        mesh->group_count == 0u || mesh->group_count > RW_VISUAL_MAX_GROUPS)
        return RW_VISUAL_INVALID_ARGUMENT;
    if (mesh->vertex_count == 0u || mesh->triangle_count == 0u)
        return RW_VISUAL_INCONSISTENT;

    for (index = 0u; index < mesh->vertex_count; ++index) {
        const RwVisualVec3 *vertex = &mesh->vertices[index];
        if (!isfinite(vertex->x) || !isfinite(vertex->y) || !isfinite(vertex->z))
            return RW_VISUAL_INCONSISTENT;
    }
    for (index = 0u; index < mesh->triangle_count; ++index) {
        const RwVisualTriangle *triangle = &mesh->triangles[index];
        if (triangle->vertex[0] >= mesh->vertex_count ||
            triangle->vertex[1] >= mesh->vertex_count ||
            triangle->vertex[2] >= mesh->vertex_count ||
            triangle->material_index >= mesh->material_count ||
            triangle->group_index >= mesh->group_count)
            return RW_VISUAL_INCONSISTENT;
    }
    for (index = 0u; index < mesh->material_count; ++index) {
        if (!name_length_valid(mesh->materials[index].name))
            return RW_VISUAL_INCONSISTENT;
    }
    for (index = 0u; index < mesh->group_count; ++index) {
        if (!name_length_valid(mesh->groups[index]))
            return RW_VISUAL_INCONSISTENT;
    }
    return RW_VISUAL_OK;
}
