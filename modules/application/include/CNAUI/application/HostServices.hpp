// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace cnaui::application
{
    /// Services of the system for an application; see Application::getHostServices().
    class HostServices
    {
    public:
        /// Opens a web page or a file with the program that the user has chosen for it. Does nothing if
        /// there is none, as in JavaFX. Only for addresses that you trust.
        void showDocument(const std::string& uri) const;
        /// The directory of the program as a `file:` address that ends with a slash.
        [[nodiscard]] std::string getCodeBase() const;
        /// The current directory in the same form.
        [[nodiscard]] std::string getDocumentBase() const;
        /// @p relative seen from @p base, both as addresses; an absolute one stays as it is.
        [[nodiscard]] std::string resolveURI(const std::string& base, const std::string& relative) const;
    };
}
