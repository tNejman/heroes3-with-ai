#pragma once

#include <aux/Visitor.hpp>

class Artifact;
class Character;
class Obstacle;
class OverworldObstacle;
class UnitStack;

using GfxVisitor = visitor::Visitor<Artifact, Obstacle, Character, OverworldObstacle, UnitStack>;
