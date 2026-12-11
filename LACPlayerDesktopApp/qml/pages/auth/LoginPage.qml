import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

Page {
    id: loginPage

    property color backgroundColor

    background: Rectangle {
        color: loginPage.backgroundColor
    }

    Rectangle {
        anchors.centerIn: parent
        color: "#C7C9D3"
        width: 480
        height: columnLayout.implicitHeight + 42 + 28
        radius: 12

        ColumnLayout {
            id: columnLayout

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 42
            anchors.rightMargin: 42
            anchors.topMargin: 42

            spacing: 18
            
            LACTextField {
                id: usernameField
                placeholderText: "Username"
                Layout.fillWidth: true
            }

            LACTextField {
                id: passwordField
                placeholderText: "Password"
                echoMode: TextInput.Password
                Layout.fillWidth: true
            }

            Label {
                id: errorLabel

                Layout.alignment: Qt.AlignCenter
                wrapMode: Text.WordWrap
                color: "#B00020"
                font.pixelSize: 13
                text: ""
            }

            Button {
                id: signInButton
                text: "Sign in"
                Layout.preferredWidth: 145
                Layout.alignment: Qt.AlignHCenter

                font.pixelSize: 16

                topPadding: 11
                bottomPadding: 11
                leftPadding: 24
                rightPadding: 24
                
                contentItem: Text {
                    text: signInButton.text
                    font: signInButton.font
                    color: "#FFFFFF"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                background: Rectangle {
                    color: signInButton.hovered ? "#353B4F" : (signInButton.down ? "#1D202C" : "#2B2D42")
                    radius: 10
                    border.width: 0
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    acceptedButtons: Qt.NoButton 
                }

                onClicked: {
                    errorLabel.text = ""

                    const error = authManager.loginUser(usernameField.text, passwordField.text)

                    if (error !== "") {
                        errorLabel.text = error
                        return
                    }

                    mainWindow.goToPage(2)
                }
            }

            Button {
                id: createAccountBtn
                text: "Don't have an account? Create one"
                Layout.alignment: Qt.AlignHCenter

                background: Rectangle {
                    color: "transparent"
                    border.width: 0
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    acceptedButtons: Qt.NoButton 
                }
                
                contentItem: Text {
                    text: createAccountBtn.text
                    color: createAccountBtn.hovered ? "#11131A" : "#272B3A"
                    font.pixelSize: 13
                    font.underline: createAccountBtn.hovered
                }

                onClicked: {
                    mainWindow.goToPage(0)
                }
            }
        }
    }
}
