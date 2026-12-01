/*!************************************************************
 * \file
 * \brief     Catalog texts as QString
 * \copyright (C) Copyright Loniric Studios\n
 *            This software is the confidential and proprietary
 *            information of Loniric Studios. You shall not disclose such
 *            confidential information and shall use it only in
 *            accordance with the terms of the license agreement
 *            you entered into with Loniric Studios.
 ***************************************************************/

#ifndef SEEKERPANEL_PANELTEXT_HPP
#define SEEKERPANEL_PANELTEXT_HPP

#include <QString>

#include <string>
#include <vector>

#include "i18n.hpp"

namespace loniric::seekerd {

// Translation of a catalog key in the user's language (see i18n.hpp).
inline QString getText(const std::string & key, const std::vector<std::string> & args = {})
{
    return QString::fromStdString(i18n::text(key, args));
}

} // namespace loniric::seekerd

#endif //SEEKERPANEL_PANELTEXT_HPP
