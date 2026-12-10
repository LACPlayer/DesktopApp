import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import LACPlayerModule

Page {
    id: loginPage

    signal loginSucceeded(string username)

    property color backgroundColor

    background: Rectangle {
        color: loginPage.backgroundColor
    }

    Rectangle {
        anchors.centerIn: parent
        color: "#C7C9D3"
        width: 480
        height: 300
        radius: 12

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 42
            anchors.topMargin: 42
            anchors.rightMargin: 42
            anchors.bottomMargin: 28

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
                    color: signInButton.hovered ? "#353B4F" : (signInButton.pressed ? "#1D202C" : "#2B2D42")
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

                    loginPage.loginSucceeded(usernameField.text)
                }
            }

            Button {
                text: "Don't have an account? Create one"

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    acceptedButtons: Qt.NoButton 
                }
            }
        }
    }
}
