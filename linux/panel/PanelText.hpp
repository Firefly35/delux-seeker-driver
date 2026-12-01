/*!************************************************************
 * \file
 * \brief     Catalog texts as QString
 * \copyright Copyright (c) 2026 Loïc Touraine\n
 *            SPDX-License-Identifier: MIT
 ***************************************************************/

#ifndef SEEKERPANEL_PANELTEXT_HPP
#define SEEKERPANEL_PANELTEXT_HPP

#include <QString>

#include <string>
#include <vector>

#include "i18n.hpp"

namespace org::seekerd {

// Translation of a catalog key in the user's language (see i18n.hpp).
inline QString getText(const std::string & key, const std::vector<std::string> & args = {})
{
    return QString::fromStdString(i18n::text(key, args));
}

} // namespace org::seekerd

#endif //SEEKERPANEL_PANELTEXT_HPP
