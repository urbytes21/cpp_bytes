#include "composite/File.hpp"
#include "composite/Folder.hpp"
#include "composite/Node.hpp"
#include "composite/Shortcut.hpp"

#include "harness/Example.h"
#include "harness/Logger.h"

using namespace dp::composite;

namespace {

/// Client code: works with any Node
void report(const Node& node) {
  LOG_S("  " << node.name() << " uses " << node.size_bytes() << " bytes");
}

}  // namespace

HARNESS_EXAMPLE("Composite",
            "tree structures where leaves and groups share one interface") {
  LOG_SECTION("Building a tree");

  Folder root{"root"};
  root.add<File>("readme.md", 1200);
  Folder& src = root.add<Folder>("src");
  src.add<File>("main.cpp", 5400);
  Folder& harness = src.add<Folder>("harness");
  harness.add<File>("Registry.cpp", 4100);
  harness.add<File>("Menu.cpp", 6300);
  root.add<Shortcut>("latest-log", "/var/log/cppbytes.log");
  root.print(1);

  LOG_SECTION("The client treats leaves and composites alike");
  report(root);
  report(src);
  report(harness);

  LOG_SECTION("Removing a subtree");
  src.remove("harness");  // unique_ptr frees the whole subtree
  root.print(1);
}
