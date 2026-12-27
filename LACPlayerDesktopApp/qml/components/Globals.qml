pragma Singleton
import QtQuick

QtObject {
    enum PageIndex {
        Register,
        Login,
        Home
    }

    enum CategoryIndex {
        Home,
        Movies,
        Series,
        Music,
        Podcasts,
        Extensions,
        Settings,
        Profile
    }

    property string username: "User"
}
