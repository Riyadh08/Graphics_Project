#ifndef SCENE_TEXTURES_H
#define SCENE_TEXTURES_H

#include <glad/glad.h>

struct SceneTextures {
    unsigned int grass = 0;
    unsigned int road = 0;
    unsigned int water = 0;
    unsigned int sky = 0;
    unsigned int boundaryWall = 0;
    unsigned int wall = 0;
    unsigned int window = 0;
    unsigned int mosque = 0;
    unsigned int medical = 0;
    unsigned int kuetWood = 0;
    unsigned int clock = 0;
    unsigned int shahidMinar = 0;
    unsigned int wood = 0;
    unsigned int doorTex = 0;
    unsigned int carpet = 0;
    unsigned int mosqueCarpet = 0;
    unsigned int washroomTile = 0;
};

extern SceneTextures g_sceneTex;

#endif
