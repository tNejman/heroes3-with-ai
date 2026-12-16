#pragma once
// Autor: Tomasz Nejman

#include <string>

#include "core/MapObject/MapObject.h"
#include "engine/Graphics/Visitor.h"
#include "engine/IGame/Coords.h"

class Building : public MapObject {
 private:
  std::string name_;

 public:
  Building( CoordPair coords, std::string name );
  void accept( Visitor& v ) const override;

  [[nodiscard]] std::string getName() const;
};