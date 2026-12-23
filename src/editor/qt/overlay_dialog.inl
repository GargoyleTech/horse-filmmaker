#include <climits>

struct OverlaySettings {
    QString material;
    QColor color=Qt::white;
    bool fullscreen=true, useSubRect=false;
    int left=0, top=0, width=1, height=1;
    int subRectLeft=0, subRectTop=0, subRectWidth=0, subRectHeight=0;
    float movementAngle=0, movementSpeed=0;
};

static bool editOverlayDialog(QWidget *parent, OverlaySettings &settings)
{
    QDialog dialog(parent);
    dialog.setWindowTitle(QObject::tr("Overlay Properties"));
    auto layout=new QVBoxLayout(&dialog);

    auto materialForm=new QFormLayout;
    layout->addLayout(materialForm);
    auto materialRow=new QHBoxLayout;
    auto path=new QLineEdit(settings.material);
    path->setReadOnly(true);
    path->setPlaceholderText(QObject::tr("No material selected"));
    materialRow->addWidget(path, 1);
    auto browse=new QPushButton(QObject::tr("Browse..."));
    browse->setAutoDefault(false);
    materialRow->addWidget(browse);
    auto materialLabel=new QLabel(QObject::tr("&Material"));
    materialLabel->setBuddy(browse);
    materialForm->addRow(materialLabel, materialRow);

    auto body=new QHBoxLayout;
    layout->addLayout(body, 1);
    auto previewColumn=new QVBoxLayout;
    body->addLayout(previewColumn);
    auto preview=new QLabel;
    preview->setAlignment(Qt::AlignCenter);
    preview->setFixedSize(224, 224);
    preview->setFrameShape(QFrame::StyledPanel);
    preview->setAutoFillBackground(true);
    preview->setBackgroundRole(QPalette::Base);
    preview->setAccessibleName(QObject::tr("Material preview"));
    previewColumn->addWidget(preview);
    auto play=new QPushButton;
    previewColumn->addWidget(play);
    previewColumn->addStretch();
    auto materialPreview=new OverlayMaterialPreview(&dialog,preview,play,QSize(212,212),
        QObject::tr("No material selected"),QObject::tr("Material preview unavailable"));

    auto refreshPreview=[&]{
        auto name=QDir::fromNativeSeparators(path->text().trimmed());
        if(name.startsWith("materials/", Qt::CaseInsensitive))name.remove(0, 10);
        if(name.endsWith(".vmt", Qt::CaseInsensitive))name.chop(4);

        materialPreview->setMaterial(name);
    };
    QObject::connect(browse, &QPushButton::clicked, &dialog, [&]{
        materialPreview->pause();
        GoboPicker picker(&dialog, path->text(), true);
        if(picker.exec()==QDialog::Accepted)path->setText(picker.value());
    });
    QObject::connect(path, &QLineEdit::textChanged, &dialog, refreshPreview);
    refreshPreview();

    auto properties=new QVBoxLayout;
    body->addLayout(properties, 1);
    auto colorForm=new QFormLayout;
    properties->addLayout(colorForm);
    auto tint=new QPushButton;
    tint->setAutoDefault(false);
    colorForm->addRow(QObject::tr("Tint and opacity"), tint);
    QColor color=settings.color;
    auto refreshTint=[&]{
        QPixmap swatch(24, 16);
        swatch.fill(Qt::white);
        QPainter painter(&swatch);
        painter.fillRect(0, 0, 8, 8, Qt::lightGray);
        painter.fillRect(16, 0, 8, 8, Qt::lightGray);
        painter.fillRect(8, 8, 8, 8, Qt::lightGray);
        painter.fillRect(swatch.rect(), color);
        painter.end();

        tint->setIcon(QIcon(swatch));
        tint->setIconSize(swatch.size());
        tint->setText(QObject::tr("%1 (%2% opacity)...")
            .arg(color.name().toUpper()).arg(qRound(color.alphaF()*100)));
    };
    QObject::connect(tint, &QPushButton::clicked, &dialog, [&]{
        const QColor chosen=ElementColors::choose(color, &dialog,
            QObject::tr("Overlay Tint and Opacity"));
        if(chosen.isValid()){
            color=chosen;
            refreshTint();
        }
    });
    refreshTint();

    auto makeBounds=[&](QWidget *group, int left, int top, int width, int height){
        auto grid=new QGridLayout(group);
        auto addField=[&](const QString &name, int value, int row, int column){
            auto label=new QLabel(name);
            auto field=new QSpinBox;
            field->setRange(INT_MIN, INT_MAX);
            field->setValue(value);
            label->setBuddy(field);
            grid->addWidget(label, row, column);
            grid->addWidget(field, row, column+1);
            return field;
        };
        struct Fields { QSpinBox *left, *top, *width, *height; };
        return Fields{
            addField(QObject::tr("Left"), left, 0, 0),
            addField(QObject::tr("Top"), top, 0, 2),
            addField(QObject::tr("Width"), width, 1, 0),
            addField(QObject::tr("Height"), height, 1, 2)
        };
    };

    auto fullscreen=new QCheckBox(QObject::tr("Fill the frame"));
    fullscreen->setChecked(settings.fullscreen);
    properties->addWidget(fullscreen);
    auto destination=new QGroupBox(QObject::tr("Frame Rectangle (pixels)"));
    properties->addWidget(destination);
    auto rectangle=makeBounds(destination, settings.left, settings.top, settings.width, settings.height);
    destination->setDisabled(settings.fullscreen);
    QObject::connect(fullscreen, &QCheckBox::toggled, destination, &QWidget::setDisabled);

    auto useSubRect=new QCheckBox(QObject::tr("Use a texture sub-rectangle"));
    useSubRect->setChecked(settings.useSubRect);
    properties->addWidget(useSubRect);
    auto textureRegion=new QGroupBox(QObject::tr("Texture Rectangle (texels)"));
    properties->addWidget(textureRegion);
    auto subRect=makeBounds(textureRegion, settings.subRectLeft, settings.subRectTop,
        settings.subRectWidth, settings.subRectHeight);
    textureRegion->setEnabled(settings.useSubRect);
    QObject::connect(useSubRect, &QCheckBox::toggled, textureRegion, &QWidget::setEnabled);
    QObject::connect(useSubRect,&QCheckBox::toggled,&dialog,[&](bool enabled){
        const auto size=preview->property("sourceSize").toSize();
        if(!enabled || size.isEmpty())return;
        if(!subRect.width->value())subRect.width->setValue(size.width());
        if(!subRect.height->value())subRect.height->setValue(size.height());
    });
    QObject::connect(fullscreen,&QCheckBox::toggled,&dialog,[&](bool full){
        const auto size=preview->property("sourceSize").toSize();
        if(full || size.isEmpty() || rectangle.width->value()!=1 || rectangle.height->value()!=1)return;
        rectangle.width->setValue(size.width());rectangle.height->setValue(size.height());
    });

    auto movement=new QGroupBox(QObject::tr("Texture Movement"));
    properties->addWidget(movement);
    auto movementForm=new QFormLayout(movement);
    auto angle=new QLineEdit(QString::number(settings.movementAngle, 'g', 9));
    auto speed=new QLineEdit(QString::number(settings.movementSpeed, 'g', 9));
    movementForm->addRow(QObject::tr("Angle (degrees)"), angle);
    movementForm->addRow(QObject::tr("Speed (texels per second)"), speed);
    properties->addStretch();

    auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    auto validateMovement=[&]{
        bool validAngle=false, validSpeed=false;
        const float parsedAngle=angle->text().toFloat(&validAngle);
        const float parsedSpeed=speed->text().toFloat(&validSpeed);
        buttons->button(QDialogButtonBox::Ok)->setEnabled(
            ((validAngle && std::isfinite(parsedAngle)) || !angle->isModified()) &&
            ((validSpeed && std::isfinite(parsedSpeed)) || !speed->isModified()));
    };
    QObject::connect(angle, &QLineEdit::textEdited, &dialog, validateMovement);
    QObject::connect(speed, &QLineEdit::textEdited, &dialog, validateMovement);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if(dialog.exec()!=QDialog::Accepted)return false;

    settings.material=path->text();
    settings.color=color;
    settings.fullscreen=fullscreen->isChecked();
    settings.left=rectangle.left->value();
    settings.top=rectangle.top->value();
    settings.width=rectangle.width->value();
    settings.height=rectangle.height->value();
    settings.useSubRect=useSubRect->isChecked();
    settings.subRectLeft=subRect.left->value();
    settings.subRectTop=subRect.top->value();
    settings.subRectWidth=subRect.width->value();
    settings.subRectHeight=subRect.height->value();
    if(angle->isModified())settings.movementAngle=angle->text().toFloat();
    if(speed->isModified())settings.movementSpeed=speed->text().toFloat();
    return true;
}
