#ifndef SUBSCRIBEPODCASTDIALOG_HPP
#define SUBSCRIBEPODCASTDIALOG_HPP

#include "../../core/PodcastFeedParser.hpp"

#include <QDialog>
#include <QNetworkAccessManager>

class QLineEdit;
class QPushButton;
class QLabel;
class QNetworkReply;

class SubscribePodcastDialog : public QDialog
{
    Q_OBJECT

public:

    explicit SubscribePodcastDialog(QWidget* parent = nullptr);
    auto podcastFeed() const -> PodcastFeed;

private:

    QLineEdit* urlInput_;
    QPushButton* checkButton_;
    QPushButton* subscribeButton_;
    QLabel* titleLabel_;
    QLabel* authorLabel_;
    QLabel* descriptionLabel_;
    QLabel* episodesLabel_;
    QLabel* coverLabel_;
    QLabel* statusLabel_;

    QNetworkAccessManager networkManager_;
    PodcastFeedParser parser_;
    PodcastFeed podcastFeed_;

    void checkFeed();
    void handleFeedDownloaded(QNetworkReply* reply);
    void downloadCoverImage(const QString& imageUrl);
    void displayFeedPreview();
    void resetPreview();
};

#endif
