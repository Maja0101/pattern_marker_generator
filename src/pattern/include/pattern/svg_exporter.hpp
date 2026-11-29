#pragma once

#include <cstdint>
#include <vector>
#include <string>

namespace pmg::pattern {

class NestedItem;
class Fabric;

}

namespace pmg::visualisation {
    
class SvgExporter {
public:
    static bool exportLayout(const std::string& filepath, 
                             const pattern::Fabric& fabric,
                             const std::vector<pattern::NestedItem>& items,
                             int64_t includedSeamAllowance, 
                             int64_t includedCuttingAllowance); 

    static bool exportFinalLayouts(const std::string& filepathPrefix,
                                   const pattern::Fabric& fabric,
                                   const std::vector<pattern::NestedItem>& items);

    static bool exportQueue(const std::string& filepath,
                            const std::vector<pattern::NestedItem>& items);
};

} // namespace pmg::visualisation