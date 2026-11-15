#pragma once

#include <fstream>
#include <string>

#include <json.hpp>

#include <aux/Err.hpp>

#include <core/Exceptions/DamagedSaveException.hpp>
#include <core/Exceptions/InvalidInputFileException.hpp>

using json = nlohmann::json;

template <typename TypeLoaded>
class IJsonLoader {
 protected:
  json data_;

  void load( const std::string& path ) {
    if ( !path.ends_with( ".json" ) ) {
      std::string message = "";
      message += typeid( TypeLoaded ).name();
      message += "-Loader Exptected to read json file but instead got: ";
      message += path;
      err::raise<InvalidInputFileException>( message );
    }
    std::ifstream file( path );
    data_ = json::parse( file );
  }
  [[nodiscard]] virtual std::shared_ptr<TypeLoaded> doGetObject() = 0;

 public:
  [[nodiscard]] IJsonLoader() = default;
  virtual ~IJsonLoader() = default;

  [[nodiscard]] std::shared_ptr<TypeLoaded> getObject() const {
    load();
    return doGetObject();
  }
};