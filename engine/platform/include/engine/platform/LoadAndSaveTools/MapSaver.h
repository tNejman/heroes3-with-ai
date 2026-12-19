#pragma once

#include <fstream>
#include <string>

#include "core/WorldMap/WorldMap.h"
#include "engine/LoadAndSaveTools/ISaver.hpp"
#include "engine/platform/LoadAndSaveTools/ISaver.hpp"

class MapSaver : public ISaver {
 private:
  // const WorldMap& map_;
  void doSave( std::ofstream& out ) const override;

 public:
  MapSaver( const std::string& path, const WorldMap& mapRef );
};