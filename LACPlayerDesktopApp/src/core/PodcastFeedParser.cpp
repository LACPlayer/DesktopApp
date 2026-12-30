#include "../../includes/core/PodcastFeedParser.hpp"

#include <QUrl>
#include <QXmlStreamReader>

auto PodcastFeedParser::parse(
    const QByteArray& xmlData, PodcastFeed& feed, QString* errorMessage
) -> bool
{
    QXmlStreamReader xml(xmlData);

    feed.episodes.clear();

    PodcastEpisode currentEpisode;
    bool insideItem = false;

    while (!xml.atEnd())
    {
        xml.readNext();
        if (xml.isStartElement())
        {
            const QString name = xml.name().toString();
            if (!insideItem)
            {
                if (name == "title")
                {
                    feed.title = xml.readElementText();
                }
                else if (name == "description")
                {
                    feed.description = xml.readElementText();
                }
                else if (name == "author")
                {
                    feed.author = xml.readElementText();
                }
                else if (name == "image")
                {
                    const auto attributes = xml.attributes();
                    if (attributes.hasAttribute("href"))
                    {
                        feed.imageUrl = attributes.value("href").toString();
                    }
                }
            }

            if (name == "item")
            {
                insideItem = true;
                currentEpisode = PodcastEpisode();
            }

            else if (insideItem)
            {
                if (name == "title")
                {
                    currentEpisode.title = xml.readElementText();
                }
                else if (name == "description")
                {
                    currentEpisode.description = xml.readElementText();
                }
                else if (name == "guid")
                {
                    currentEpisode.guid = xml.readElementText();
                }
                else if (name == "pubDate")
                {
                    currentEpisode.publicationDate = xml.readElementText();
                }
                else if (name == "duration")
                {
                    currentEpisode.duration = xml.readElementText();
                }
                else if (name == "enclosure")
                {
                    currentEpisode.audioUrl = xml.attributes().value("url").toString();
                }
                else if (name == "image")
                {
                    currentEpisode.imageUrl = xml.attributes().value("href").toString();
                }
            }
        }

        else if (xml.isEndElement() && xml.name() == QStringView(u"item"))
        {
            if (currentEpisode.guid.isEmpty())
            {
                currentEpisode.guid = currentEpisode.audioUrl;
            }
            if (!currentEpisode.guid.isEmpty())
            {
                feed.episodes.append(currentEpisode);
            }
            insideItem = false;
        }
    }

    if (xml.hasError())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = xml.errorString();
        }
        return false;
    }

    if (feed.title.trimmed().isEmpty())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = "The RSS feed does not contain a podcast title.";
        }
        return false;
    }
    return true;
}
