from conan import ConanFile
from conan.tools.cmake import cmake_layout

class EyeScanConan(ConanFile):
    name = "eyescan"
    version = "1.0"

    requires = (
      "nlohmann_json/3.12.0",
      "opencv-armv8/4.14.0@mrgi/release",
      "yaml-cpp/0.9.0"
    )

    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeDeps", "CMakeToolchain"

    def configure(self):
      self.settings.compiler.cppstd = "20"

    def layout(self):
      cmake_layout(self)
