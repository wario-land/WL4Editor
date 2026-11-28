#-------------------------------------------------
#
# Project created by QtCreator 2018-05-20T20:34:45
#
#-------------------------------------------------

QT += core gui
QT += qml        # Need this to compile QJSEngine
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
QT += multimedia

TARGET = WL4Editor
TEMPLATE = app

include(./ThirdParty/QHexView/QHexView.pri)

RC_ICONS = images/icon.ico

RESOURCES += WL4Editor.qrc

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++2a strict_c++

# idk why this part works, but it works
# msvc compiler can get "-fpermissive" without showing error
# while mingw compiler will showing error when getting "/Zc:__cplusplus" and "/permissive-" required by Qt6
# things for mingw
QMAKE_CXXFLAGS = -fpermissive
# things for msvc
msvc* {
QMAKE_CXXFLAGS += /Zc:__cplusplus
QMAKE_CXXFLAGS += /permissive-
QMAKE_CXXFLAGS += /MP
}

SOURCES += \
    Dialog/AnimatedTileGroupEditorDialog.cpp \
    Dialog/ChunkManagerDialog.cpp \
    Dialog/ChunkManagerTreeView.cpp \
    Dialog/GraphicManagerDialog.cpp \
    Dialog/SelectColorDialog.cpp \
    Dialog/SelectColorDialog_PaletteBar.cpp \
    Dialog/SoundManagerDialog.cpp \
    Dialog/SpritesEditorDialog.cpp \
    Dialog/SpritesEditorDialog_PaletteGraphicView.cpp \
    Dialog/SpritesEditorDialog_SpriteTileMapGraphicView.cpp \
    Dialog/TilesetEditor_Tile8x8EditorGraphicView.cpp \
    Dialog/WallPaintEditorDialog.cpp \
    DockWidget/OutputDockWidget.cpp \
    FileIOUtils.cpp \
    AssortedGraphicUtils.cpp \
    AssortedGraphicIO.cpp \
    PatchIO.cpp \
    LevelComponents/AnimatedTile8x8Group.cpp \
    LevelComponents/LevelDoorVector.cpp \
    PCG/Graphics/TileUtils.cpp \
    ScriptInterface.cpp \
    Sound/SoundDatabase.cpp \
    Sound/SoundEnvelope.cpp \
    Sound/SoundExport.cpp \
    Sound/SoundFontReader.cpp \
    Sound/SoundFontWriter.cpp \
    Sound/SoundImporter.cpp \
    Sound/SoundMidiExporter.cpp \
    Sound/SoundMPlayCompiler.cpp \
    Sound/SoundMPlayDecoder.cpp \
    Sound/SoundMPlaySourceNormalizer.cpp \
    Sound/SoundProjectLayout.cpp \
    Sound/SoundVanillaReference.cpp \
    Sound/SoundParser.cpp \
    Sound/SoundPsgIO.cpp \
    Sound/SoundSAssembler.cpp \
    Sound/SoundSExporter.cpp \
    Sound/SoundSave.cpp \
    Sound/SoundTypes.cpp \
    Sound/SoundWavIO.cpp \
    main.cpp \
    WL4EditorWindow.cpp \
    LevelComponents/Level.cpp \
    LevelComponents/Room.cpp \
    LevelComponents/Layer.cpp \
    LevelComponents/Tile.cpp \
    LevelComponents/Tileset.cpp \
    ROMUtils.cpp \
    WallPaintUtils.cpp \
    Operation.cpp \
    Dialog/ChooseLevelDialog.cpp \
    DockWidget/Tile16DockWidget.cpp \
    DockWidget/TileGraphicsView.cpp \
    EditorWindow/MainGraphicsView.cpp \
    LevelComponents/EntitySet.cpp \
    Dialog/LevelConfigDialog.cpp \
    DockWidget/EditModeDockWidget.cpp \
    Dialog/RoomConfigDialog.cpp \
    Dialog/RoomPreviewGraphicsView.cpp \
    Dialog/DoorConfigDialog.cpp \
    LevelComponents/Entity.cpp \
    DockWidget/EntitySetDockWidget.cpp \
    ChunkUtils.cpp \
    Compress.cpp \
    DockWidget/CameraControlDockWidget.cpp \
    Dialog/PatchManagerDialog.cpp \
    Dialog/PatchManagerTableView.cpp \
    PatchUtils.cpp \
    Dialog/PatchEditDialog.cpp \
    Dialog/TilesetEditDialog.cpp \
    SettingsUtils.cpp \
    Dialog/TilesetEditor_Tile16MapGraphicView.cpp \
    Dialog/TilesetEditor_Tile8x8MapGraphicView.cpp \
    Dialog/TilesetEditor_PaletteGraphicView.cpp \
    Dialog/CreditsEditDialog.cpp \
    Dialog/CreditEditor_TableView.cpp

HEADERS += \
    Dialog/AnimatedTileGroupEditorDialog.h \
    Dialog/ChunkManagerDialog.h \
    Dialog/ChunkManagerTreeView.h \
    Dialog/GraphicManagerDialog.h \
    Dialog/SelectColorDialog.h \
    Dialog/SelectColorDialog_PaletteBar.h \
    Dialog/SoundManagerDialog.h \
    Dialog/SpritesEditorDialog.h \
    Dialog/SpritesEditorDialog_PaletteGraphicView.h \
    Dialog/SpritesEditorDialog_SpriteTileMapGraphicView.h \
    Dialog/TilesetEditor_Tile8x8EditorGraphicView.h \
    Dialog/WallPaintEditorDialog.h \
    DockWidget/OutputDockWidget.h \
    FileIOUtils.h \
    AssortedGraphicUtils.h \
    AssortedGraphicIO.h \
    PatchIO.h \
    ChunkUtils.h \
    LevelComponents/AnimatedTile8x8Group.h \
    LevelComponents/LevelDoorVector.h \
    PCG/Graphics/TileUtils.h \
    ScriptInterface.h \
    Sound/SoundDatabase.h \
    Sound/SoundEnvelope.h \
    Sound/SoundExport.h \
    Sound/SoundFontReader.h \
    Sound/SoundFontWriter.h \
    Sound/SoundImporter.h \
    Sound/SoundMidiExporter.h \
    Sound/SoundMPlayCompiler.h \
    Sound/SoundMPlayDecoder.h \
    Sound/SoundMPlaySourceNormalizer.h \
    Sound/SoundProjectLayout.h \
    Sound/SoundVanillaReference.h \
    Sound/SoundParser.h \
    Sound/SoundPsgIO.h \
    Sound/SoundSAssembler.h \
    Sound/SoundSExporter.h \
    Sound/SoundSave.h \
    Sound/SoundTypes.h \
    Sound/SoundWavIO.h \
    WL4EditorWindow.h \
    LevelComponents/Level.h \
    LevelComponents/Room.h \
    LevelComponents/Layer.h \
    ROMUtils.h \
    WL4Constants.h \
    WallPaintUtils.h \
    LevelComponents/Tile.h \
    LevelComponents/Tileset.h \
    Dialog/ChooseLevelDialog.h \
    DockWidget/Tile16DockWidget.h \
    DockWidget/TileGraphicsView.h \
    EditorWindow/MainGraphicsView.h \
    LevelComponents/EntitySet.h \
    Dialog/LevelConfigDialog.h \
    DockWidget/EditModeDockWidget.h \
    Operation.h \
    Dialog/RoomConfigDialog.h \
    Dialog/RoomPreviewGraphicsView.h \
    Dialog/DoorConfigDialog.h \
    LevelComponents/Entity.h \
    DockWidget/EntitySetDockWidget.h \
    Compress.h \
    DockWidget/CameraControlDockWidget.h \
    WL4Application.h \
    Dialog/PatchManagerDialog.h \
    Dialog/PatchManagerTableView.h \
    PatchUtils.h \
    Dialog/PatchEditDialog.h \
    Dialog/TilesetEditDialog.h \
    SettingsUtils.h \
    Dialog/TilesetEditor_Tile16MapGraphicView.h \
    Dialog/TilesetEditor_Tile8x8MapGraphicView.h \
    Dialog/TilesetEditor_PaletteGraphicView.h \
    Themes.h \
    Dialog/CreditsEditDialog.h \
    Dialog/CreditEditor_TableView.h

FORMS += \
    Dialog/AnimatedTileGroupEditorDialog.ui \
    Dialog/ChunkManagerDialog.ui \
    Dialog/GraphicManagerDialog.ui \
    Dialog/SelectColorDialog.ui \
    Dialog/SoundManagerDialog.ui \
    Dialog/SpritesEditorDialog.ui \
    Dialog/WallPaintEditorDialog.ui \
    DockWidget/OutputDockWidget.ui \
    WL4EditorWindow.ui \
    Dialog/ChooseLevelDialog.ui \
    DockWidget/Tile16DockWidget.ui \
    Dialog/LevelConfigDialog.ui \
    DockWidget/EditModeDockWidget.ui \
    Dialog/RoomConfigDialog.ui \
    Dialog/DoorConfigDialog.ui \
    DockWidget/EntitySetDockWidget.ui \
    DockWidget/CameraControlDockWidget.ui \
    Dialog/PatchManagerDialog.ui \
    Dialog/PatchEditDialog.ui \
    Dialog/TilesetEditDialog.ui \
    Dialog/CreditsEditDialog.ui
