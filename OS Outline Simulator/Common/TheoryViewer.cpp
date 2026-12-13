#include "Common/TheoryViewer.h"

#include <iostream>
#include <sstream>

#include "Common/ConsoleUI.h"
#include "Common/InputUtils.h"

namespace osim::theory {

namespace {

void printWrappedBlock(const std::string& text, std::size_t maxWidth = 72) {
    std::istringstream paragraphs(text);
    std::string paragraph;
    while (std::getline(paragraphs, paragraph)) {
        if (paragraph.empty()) {
            std::cout << "\n";
            continue;
        }
        std::istringstream words(paragraph);
        std::string word;
        std::size_t lineLen = 0;
        std::cout << "  ";
        while (words >> word) {
            if (lineLen > 0 && lineLen + 1 + word.size() > maxWidth) {
                std::cout << "\n  " << word;
                lineLen = word.size();
            } else {
                if (lineLen > 0) {
                    std::cout << " ";
                    ++lineLen;
                }
                std::cout << word;
                lineLen += word.size();
            }
        }
        std::cout << "\n";
    }
}

} // namespace

void displayTopic(const TheoryTopic& topic, const std::string& breadcrumb) {
    ui::clearScreen();
    ui::printAppBanner();
    ui::printSectionHeader(topic.title, breadcrumb);

    if (!topic.syllabusRef.empty()) {
        std::cout << ui::colorize("Syllabus Reference: ", ui::Color::Cyan) << topic.syllabusRef << "\n\n";
    }

    if (!topic.definition.empty()) {
        std::cout << ui::colorize("[Definition & Overview]", ui::Color::Yellow) << "\n";
        printWrappedBlock(topic.definition);
        std::cout << "\n";
    }

    if (!topic.keyPoints.empty()) {
        std::cout << ui::colorize("[Key Concepts]", ui::Color::Yellow) << "\n";
        for (const auto& point : topic.keyPoints) {
            std::cout << "  * " << point << "\n";
        }
        std::cout << "\n";
    }

    if (!topic.example.empty()) {
        std::cout << ui::colorize("[Example]", ui::Color::Yellow) << "\n";
        printWrappedBlock(topic.example);
        std::cout << "\n";
    }

    if (!topic.asciiDiagram.empty()) {
        std::cout << ui::colorize("[Diagram]", ui::Color::Yellow) << "\n";
        std::cout << topic.asciiDiagram << "\n";
    }
}

void runTheoryBrowser(const std::string& moduleTitle,
                      const std::string& breadcrumb,
                      const std::vector<TheoryTopic>& topics) {
    if (topics.empty()) {
        ui::clearScreen();
        ui::printSectionHeader(moduleTitle + " - Theory", breadcrumb);
        ui::printWarning("No theory topics registered yet for this module.");
        ui::pauseForEnter();
        return;
    }

    while (true) {
        ui::clearScreen();
        ui::printAppBanner();
        ui::printSectionHeader(moduleTitle + " - Theory Topics", breadcrumb);

        for (std::size_t i = 0; i < topics.size(); ++i) {
            std::cout << ui::colorize("  [" + std::to_string(i + 1) + "] ", ui::Color::Cyan)
                      << topics[i].title;
            if (!topics[i].syllabusRef.empty()) {
                std::cout << ui::colorize("  (" + topics[i].syllabusRef + ")", ui::Color::Blue);
            }
            std::cout << "\n";
        }
        std::cout << ui::colorize("  [0] ", ui::Color::Cyan) << "Back\n";
        ui::printDivider('-', 76);

        int choice = 0;
        if (!input::readInt("Select topic (0-" + std::to_string(topics.size()) + "): ",
                            0, static_cast<int>(topics.size()), choice)) {
            return;
        }
        if (choice == 0) {
            return;
        }

        std::size_t idx = static_cast<std::size_t>(choice - 1);
        while (true) {
            displayTopic(topics[idx], breadcrumb + " > " + topics[idx].title);
            ui::printDivider('-', 76);
            std::cout << "  Topic " << (idx + 1) << " of " << topics.size()
                      << "  |  [1] Next  [2] Previous  [0] Topic List\n";
            int nav = 0;
            if (!input::readInt("Navigation choice (0-2): ", 0, 2, nav)) {
                return;
            }
            if (nav == 0) {
                break;
            }
            if (nav == 1) {
                idx = (idx + 1) % topics.size();
            } else {
                idx = (idx == 0) ? (topics.size() - 1) : (idx - 1);
            }
        }
    }
}

} // namespace osim::theory
