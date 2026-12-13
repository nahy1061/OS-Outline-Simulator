#pragma once

#include <string>
#include <vector>

namespace osim::theory {

struct TheoryTopic {
    std::string title;
    std::string syllabusRef;
    std::string definition;
    std::vector<std::string> keyPoints;
    std::string example;
    std::string asciiDiagram;
};

/// Displays a single formatted theory topic with definition, points, example, and diagram.
void displayTopic(const TheoryTopic& topic, const std::string& breadcrumb = "");

/// Interactive browser for a module's collection of theory topics.
void runTheoryBrowser(const std::string& moduleTitle,
                      const std::string& breadcrumb,
                      const std::vector<TheoryTopic>& topics);

} // namespace osim::theory
