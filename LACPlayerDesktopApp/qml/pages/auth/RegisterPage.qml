import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import LACPlayerModule

Page {
    id: registerPage

    property color backgroundColor

    background: Rectangle {
        color: registerPage.backgroundColor
    }

    MessageDialog {
        id: infoDialog
        title: ""
        text: ""
        buttons: MessageDialog.Ok

        onAccepted: {
            mainWindow.goToPage(Enum.PageIndex.Login)
        }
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

            RowLayout {
                spacing: 36

                LACTextField {
                    id: lastNameField
                    placeholderText: "Last name"
                    Layout.fillWidth: true
                }

                LACTextField {
                    id: firstNameField
                    placeholderText: "First name"
                    Layout.fillWidth: true
                }
            }

            LACTextField {
                id: emailField
                placeholderText: "Email address"
                Layout.fillWidth: true
            }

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

            LACTextField {
                id: confirmPasswordField
                placeholderText: "Confirm Password"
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
                id: submitButton

                text: "Submit"
                Layout.preferredWidth: 145
                Layout.alignment: Qt.AlignHCenter

                topPadding: 11
                bottomPadding: 11
                leftPadding: 24
                rightPadding: 24

                background: Rectangle {
                    radius: 10
                    border.width: 0
                    color: submitButton.down ? "#1D202C" : (submitButton.hovered ? "#353B4F" : "#2b2d42")
                }

                contentItem: Text {
                    text: submitButton.text
                    color: "#FFFFFF"
                    font.pixelSize: 16
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }

                onClicked: {
                    if (passwordField.text != confirmPasswordField.text) {
                        errorLabel.text = "Passwords do not match."
                        return;
                    }

                    const error = authManager.registerUser(
                            firstNameField.text,
                            lastNameField.text,
                            emailField.text,
                            usernameField.text,
                            passwordField.text
                    );

                    if (error !== "") {
                        errorLabel.text = error;
                        return;
                    }

                    infoDialog.title = "Account created successfully!"
                    infoDialog.text = "You can now sign in."
                    infoDialog.open()
                }
            }

            Button {
                id: loginInBtn
                text: "Already have an account? Sign In"
                Layout.alignment: Qt.AlignHCenter

                background: Rectangle {
                    color: "transparent"
                    border.width: 0
                }

                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                
                contentItem: Text {
                    text: loginInBtn.text
                    color: loginInBtn.hovered ? "#11131A" : "#272B3A"
                    font.pixelSize: 13
                    font.underline: loginInBtn.hovered
                }

                onClicked: {
                    lastNameField.clear()
                    firstNameField.clear()
                    emailField.clear()
                    usernameField.clear()
                    passwordField.clear()
                    confirmPasswordField.clear()
                    mainWindow.goToPage(Enum.PageIndex.Login)
                }
            }
        }
    }
}
