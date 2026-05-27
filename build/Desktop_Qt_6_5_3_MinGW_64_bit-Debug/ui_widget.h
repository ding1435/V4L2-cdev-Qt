/********************************************************************************
** Form generated from reading UI file 'widget.ui'
**
** Created by: Qt User Interface Compiler version 6.5.3
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WIDGET_H
#define UI_WIDGET_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Widget
{
public:
    QWidget *widget;
    QVBoxLayout *verticalLayout;
    QLabel *previewLabel;
    QLabel *statusLabel;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer;
    QPushButton *picture_pushButton;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *camera_pushButton;
    QSpacerItem *horizontalSpacer_3;

    void setupUi(QWidget *Widget)
    {
        if (Widget->objectName().isEmpty())
            Widget->setObjectName("Widget");
        Widget->resize(440, 360);
        widget = new QWidget(Widget);
        widget->setObjectName("widget");
        widget->setGeometry(QRect(50, 60, 340, 254));
        verticalLayout = new QVBoxLayout(widget);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        previewLabel = new QLabel(widget);
        previewLabel->setObjectName("previewLabel");
        previewLabel->setMinimumSize(QSize(320, 180));
        previewLabel->setStyleSheet(QString::fromUtf8("background-color: rgb(245, 245, 245);\n"
"color: rgb(90, 90, 90);"));
        previewLabel->setFrameShape(QFrame::Box);
        previewLabel->setAlignment(Qt::AlignCenter);
        previewLabel->setWordWrap(true);

        verticalLayout->addWidget(previewLabel);

        statusLabel = new QLabel(widget);
        statusLabel->setObjectName("statusLabel");
        statusLabel->setAlignment(Qt::AlignCenter);

        verticalLayout->addWidget(statusLabel);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        picture_pushButton = new QPushButton(widget);
        picture_pushButton->setObjectName("picture_pushButton");
        picture_pushButton->setMinimumSize(QSize(100, 50));
        picture_pushButton->setStyleSheet(QString::fromUtf8("border-image: url(:/picture.png);"));

        horizontalLayout->addWidget(picture_pushButton);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);

        camera_pushButton = new QPushButton(widget);
        camera_pushButton->setObjectName("camera_pushButton");
        camera_pushButton->setMinimumSize(QSize(100, 50));
        camera_pushButton->setStyleSheet(QString::fromUtf8("border-image: url(:/camera.png);"));

        horizontalLayout->addWidget(camera_pushButton);

        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_3);


        verticalLayout->addLayout(horizontalLayout);


        retranslateUi(Widget);

        QMetaObject::connectSlotsByName(Widget);
    } // setupUi

    void retranslateUi(QWidget *Widget)
    {
        Widget->setWindowTitle(QCoreApplication::translate("Widget", "Widget", nullptr));
        previewLabel->setText(QCoreApplication::translate("Widget", "Image Preview", nullptr));
        statusLabel->setText(QCoreApplication::translate("Widget", "Status", nullptr));
        picture_pushButton->setText(QString());
        camera_pushButton->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class Widget: public Ui_Widget {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WIDGET_H
