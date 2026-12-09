#pragma once

#include "Mc1GameState.h"

// the create functions of the models of class 10 (the features of the level)

Type_Mc1Entity* CreateScenery00_3A490_3A810(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery01_3A510_3A890(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery02_3A570_3A8F0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery03_3A5D0_3A950(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery04_3A640_3A9C0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery05_3A6B0_3AA30(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery06_3A730_3AAB0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery07_3A7D0_3AB50(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery08_3A870_3ABF0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery09_3A8D0_3AC50(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery10_3A930_3ACB0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery11_3A9A0_3AD20(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery12_3AA10_3AD90(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery13_3AAA0_3AE20(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery14_3AB40_3AEC0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery15_3ABE0_3AF60(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery16_3ACC0_3B040(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery17_3AC70_3AFF0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery18_3ADB0_3B130(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery19_3AE00_3B180(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery23_3AE80_3B200(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery25_3AF00_3B280(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery26_3AF80_3B300(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery27_3B000_3B380(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery28_3B060_3B3E0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery29_3B120_3B4A0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery30_3B0C0_3B440(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery31_3B1D0_3B550(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery50_3B2A0_3B620(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery32_3B180_3B500(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery51_3B230_3B5B0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery34_3B300_3B680(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery35_3B3D0_3B750(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery36_3B3E0_3B760(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery38_3B460_3B7E0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery33_3B4D0_3B850(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery39_3B5A0_3B920(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery40_3B620_3B9A0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery41_3B760_3BAE0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery42_3B7B0_3BB30(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery43_3B6F0_3BA70(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery44_3B800_3BB80(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery45_3B690_3BA10(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery52_3B860_3BBE0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery53_3B8E0_3BC60(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery54_3B970_3BCB0(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery55_3BA00_3BD40(Type_Mc1Position* position);
Type_Mc1Entity* CreateScenery56_3BA90_3BDD0(Type_Mc1Position* position);
void SetManaSprite_274D0_274D0(Type_Mc1Entity* entity);
// the sprite of a mana ball by its mana and the colour of its owner (274D0), step: the size 0-7
int16_t ManaSprite(const Type_Mc1Entity* entity, int16_t* step);
bool IsManaSprite(int16_t sprite);
