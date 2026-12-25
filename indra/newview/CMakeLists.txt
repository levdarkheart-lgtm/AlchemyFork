# -*- cmake -*-

list(APPEND CMAKE_MESSAGE_CONTEXT viewer)

include(BuildVersion)
include(TemplateCheck)

set(AL_VIEWER_BINARY_NAME "alchemy-bin" CACHE STRING "The name of the viewer executable to create.")

# Generate version vars header
configure_file(llversioninfovars.h.in llversioninfovars.h @ONLY)

if(AL_BUILD_VIEWER)
  # Javascript files for 3D snapshot functionality
  configure_file(
    "${INDRA_SOURCE_DIR}/externals/js/CubemapToEquirectangular.js"
    "${CMAKE_CURRENT_SOURCE_DIR}/skins/default/html/common/equirectangular/js/CubemapToEquirectangular.js"
    COPYONLY
  )
  configure_file(
    "${INDRA_SOURCE_DIR}/externals/js/jpeg_encoder_basic.js"
    "${CMAKE_CURRENT_SOURCE_DIR}/skins/default/html/common/equirectangular/js/jpeg_encoder_basic.js"
    COPYONLY
  )
  configure_file(
    "${INDRA_SOURCE_DIR}/externals/js/three.min.js"
    "${CMAKE_CURRENT_SOURCE_DIR}/skins/default/html/common/equirectangular/js/three.min.js"
    COPYONLY
  )
  configure_file(
    "${INDRA_SOURCE_DIR}/externals/js/OrbitControls.js"
    "${CMAKE_CURRENT_SOURCE_DIR}/skins/default/html/common/equirectangular/js/OrbitControls.js"
    COPYONLY
  )
endif()

# What the tests read from this source tree as the viewer does: the grid's
# LSL definitions, and the fonts the UI tests lay text out in with
# LLUI_TEST_APP_DIR as their application directory. Staged for a build of
# the tests alone as well, which would otherwise find no definitions and
# lay text out in whatever fonts the host has.
if(AL_BUILD_VIEWER OR AL_BUILD_TESTS)
  # LSL Definitions
  find_package(unofficial-lsl-definitions CONFIG REQUIRED)
  configure_file(
    "${LSL_DEFINITIONS_DIR}/lsl_keywords.xml"
    "${CMAKE_CURRENT_SOURCE_DIR}/app_settings/keywords_lsl_default.xml"
    COPYONLY
  )
  configure_file(
    "${LSL_DEFINITIONS_DIR}/lua_keywords.xml"
    "${CMAKE_CURRENT_SOURCE_DIR}/app_settings/keywords_lua_default.xml"
    COPYONLY
  )
  # The rest of the definitions, for the analyzers: the Luau type
  # definitions, their documentation and the LSL builtins, laid out as the
  # install step lays them out, so that a build-tree run finds them in the
  # same place an installed viewer does.
  foreach(definition builtins.txt secondlife.d.luau secondlife.docs.json)
    configure_file(
      "${LSL_DEFINITIONS_DIR}/${definition}"
      "${CMAKE_CURRENT_SOURCE_DIR}/app_settings/syntax_default/${definition}"
      COPYONLY
    )
  endforeach()

  find_package(unofficial-alchemy-fonts CONFIG REQUIRED)
  message(VERBOSE "Copying fonts from ${ALCHEMY_FONTS_DIR}")
  file(GLOB FONT_FILE_GLOB_LIST "${ALCHEMY_FONTS_DIR}/*")
  file(COPY ${FONT_FILE_GLOB_LIST} DESTINATION "${CMAKE_CURRENT_SOURCE_DIR}/fonts")
endif()

if(AL_BUILD_VIEWER)
  # Copy over the Emoji/shortcodes mapping XML files (and create dependency
  # if they are changed, CMake will run again and copy over new versions)
  find_package(unofficial-emoji-shortcodes CONFIG REQUIRED)
  message(VERBOSE "Copying emoji shortcode mappings from ${EMOJI_SHORTCODES_XUI_DIR}")
  set(emoji_mapping_src_folder ${EMOJI_SHORTCODES_XUI_DIR})
  set(emoji_mapping_dst_folder ${CMAKE_CURRENT_SOURCE_DIR}/skins/default/xui)

  # Turkish (tr) is in the generator's ALLOWED_FOLDERS but not yet shipped
  # in the emojibase data we consume; add it here once the upstream port
  # starts producing tr/emoji_characters.xml.
  set(country_codes "da;de;en;es;fr;it;ja;pl;pt;ru;zh")
  foreach(elem ${country_codes})
    set(emoji_mapping_src_file "${emoji_mapping_src_folder}/${elem}/emoji_characters.xml")
    set(emoji_mapping_dst_file "${emoji_mapping_dst_folder}/${elem}/emoji_characters.xml")
    configure_file(${emoji_mapping_src_file} ${emoji_mapping_dst_file} COPYONLY)
  endforeach()

  # Copy Icons
  # Replace the icons with the appropriate ones for the channel
  # ('test' is the default)
  set(ICON_PATH "test")
  set(VIEWER_MACOSX_PHASE "d")
  string(TOLOWER ${AL_CHANNEL} channel_lower)
  if(channel_lower MATCHES "^alchemy release")
    set(ICON_PATH "release")
    set(VIEWER_MACOSX_PHASE "f")
  elseif(channel_lower MATCHES "^alchemy beta")
    set(ICON_PATH "beta")
    set(VIEWER_MACOSX_PHASE "b")
  elseif(channel_lower MATCHES "^alchemy project")
    set(ICON_PATH "project")
    set(VIEWER_MACOSX_PHASE "a")
  endif()
  message(VERBOSE "Copying icons for ${ICON_PATH}")

  find_package(unofficial-alchemy-branding CONFIG REQUIRED)
  set(BRANDING_SOURCE_DIR "${ALCHEMY_BRANDING_DIR}")
  # Linux's window takes the hicolor PNGs installed for the desktop entry
  # (ViewerInstall.cmake), and macOS's the bundle's alchemy.icns.
  if(WINDOWS)
    file(
      COPY_FILE "${BRANDING_SOURCE_DIR}/viewer/icons/${ICON_PATH}/alchemy.ico"
      "${CMAKE_CURRENT_SOURCE_DIR}/res/ll_icon.ico"
      ONLY_IF_DIFFERENT
    )
  endif()

  set(
    viewer_SOURCES
    ao.cpp
    aoengine.cpp
    aoset.cpp
    alapplinks.cpp
    albakeproxies.cpp
    alsky.cpp
    altextureboost.cpp
    alassetblocklist.cpp
    alnativeframeplan.cpp
    alavataractions.cpp
    alavatargroups.cpp
    alchatautocomplete.cpp
    alchatbar.cpp
    alchatcommand.cpp
    alchattimestamp.cpp
    alcheatcodes.cpp
    alcinematicmode.cpp
    alclassifieditem.cpp
    alcolorpopover.cpp
    alcolorwheelctrl.cpp
    alcolorwheelmodel.cpp
    alcurveeditorctrl.cpp
    alcurvemodel.cpp
    aldaycyclelandmarks.cpp
    alderenderlist.cpp
    aldroptarget.cpp
    alfarplaneoverlay.cpp
    almetalbenchmark.cpp
    alquietdiagnostics.cpp
    alprobereadiness.cpp
    alfloaterblocked.cpp
    alfloaterdirectory.cpp
    alfloaterevent.cpp
    alfloaterexploresounds.cpp
    alfloaterfeedback.cpp
    alfloaterfeedbackpreview.cpp
    alfloatergenerictext.cpp
    alfloatergroupprofile.cpp
    alfloaterlightbox.cpp
    alfloaterparticleeditor.cpp
    alfloaterprofilelegacy.cpp
    alfloaterprogressview.cpp
    alfloaterregiontracker.cpp
    alfloatersceneexplorer.cpp
    alfloatersceneexplorerfilters.cpp
    alfloaterscopes.cpp
    alfloatertransactionlog.cpp
    alrenderisolation.cpp
    alrendersizeoverride.cpp
    alsceneexplorerpredicate.cpp
    alsnapshotcutout.cpp
    alscopedata.cpp
    alscriptanalysis.cpp
    alscriptanalysislane.cpp
    alscriptanalyzers.cpp
    alscriptcontentsindex.cpp
    alscriptcrumbsbar.cpp
    alscriptdiskmasters.cpp
    alscriptexplorermodel.cpp
    alscriptexplorerpane.cpp
    alscriptexplorertree.cpp
    alscriptexternaleditor.cpp
    alfloaterscriptpreferences.cpp
    alscriptinspectorpane.cpp
    alscriptincluderesolver.cpp
    alscriptinventoryindex.cpp
    alscriptkeymap.cpp
    alscriptkeypresets.cpp
    alpanelscriptaliases.cpp
    alpanelscriptkeymap.cpp
    alscriptlinkbadges.cpp
    alscriptlinkpane.cpp
    alscriptlinkscripts.cpp
    alscriptlookup.cpp
    alscriptmasteradopt.cpp
    alscriptmasterfanout.cpp
    alscriptmastertoasts.cpp
    alscriptmasterupload.cpp
    alscriptobjectcheck.cpp
    alscriptrecompile.cpp
    alscriptnavigation.cpp
    alscriptmodules.cpp
    alscriptnoticebar.cpp
    alscriptitemdrop.cpp
    alnotecardembedded.cpp
    alnotecardworld.cpp
    alscriptoutlinepane.cpp
    alscriptoutputpane.cpp
    alscriptpreprocessor.cpp
    alscriptproblemspane.cpp
    alscriptreferencespane.cpp
    alscriptregionusage.cpp
    alscriptsaveflow.cpp
    alscriptsearch.cpp
    alscriptsearchpane.cpp
    alscriptsnippets.cpp
    alscriptstudioaccount.cpp
    alscriptstudiocaret.cpp
    alscriptstudiochecking.cpp
    alscriptstudiocommands.cpp
    alscriptstudiocomparepairs.cpp
    alscriptstudiocomparewith.cpp
    alscriptstudioexpandedcompare.cpp
    alscriptstudiodiskmasters.cpp
    alscriptstudiodoc.cpp
    alscriptstudiofileio.cpp
    alscriptstudioglue.cpp
    alscriptstudiofiles.cpp
    alscriptstudioorphans.cpp
    alscriptstudioplaces.cpp
    alscriptstudiohistory.cpp
    alscriptstudiomasters.cpp
    alscriptstudiomerging.cpp
    alscriptstudiorecovery.cpp
    alscriptstudioselections.cpp
    alrecovery.cpp
    alrecoverykeeper.cpp
    alscriptstudiosaving.cpp
    alscriptstudioviewer.cpp
    alscriptstudiovim.cpp
    alfollowednotecard.cpp
    alscriptstudiosnippetnotecard.cpp
    alscriptstudiovimrc.cpp
    alscriptstudioweighing.cpp
    alscriptstudiowords.cpp
    alscripttheme.cpp
    alscripttypes.cpp
    alscriptweightspane.cpp
    alscriptworkspace.cpp
    alterrainsurfacemaps.cpp
    alwatersurface.cpp
    alfloaterscriptstudio.cpp
    alfloaterwebprofile.cpp
    alfloaterxuilibrary.cpp
    alfloaterxuistudio.cpp
    alviewcapture.cpp
    algradehistory.cpp
    alhoverglow.cpp
    allegacynotificationwellwindow.cpp
    allightboxdirectory.cpp
    almotionpredictor.cpp
    alobjectproperties.cpp
    alagentlocationformat.cpp
    alcrashreporter.cpp
    alcrashreporter_run.cpp
    alfeedback.cpp
    alfeedback_send.cpp
    alfeedbackoutbox.cpp
    alpanelaomini.cpp
    alparceliconstrip.cpp
    alpanelaopulldown.cpp
    alpanelavatarlegacy.cpp
    alpanelclassified.cpp
    alpanelclassifiededit.cpp
    alpaneleventinfo.cpp
    alpanelmusicticker.cpp
    alpanelpick.cpp
    alpanelprofilelegacy.cpp
    alpanelquicksettings.cpp
    alpanelquicksettingspulldown.cpp
    alpanelradaralert.cpp
    alpanelsearchbase.cpp
    alpanelsearchclassifieds.cpp
    alpanelsearchevents.cpp
    alpanelsearchgroups.cpp
    alpanelsearchlandsales.cpp
    alpanelsearchpeople.cpp
    alpanelsearchplaces.cpp
    alpanelsearchweb.cpp
    alpanelstreaminfo.cpp
    alpickitem.cpp
    alsceneexplorermodel.cpp
    alselectionoutline.cpp
    alstreaminfo.cpp
    altoolalign.cpp
    altoolscenepicker.cpp
    alunzip.cpp
    alviewermenu.cpp
    alwhitebalancesolver.cpp
    fsfloaterposer.cpp
    fsjointpose.cpp
    fsmaniprotatejoint.cpp
    fsmaniptranslatejoint.cpp
    fsposeranimator.cpp
    fsposestate.cpp
    fsposingmotion.cpp
    gltf/asset.cpp
    gltf/accessor.cpp
    gltf/primitive.cpp
    gltf/animation.cpp
    gltf/llgltfloader.cpp
    groupchatlistener.cpp
    llaccountingcostmanager.cpp
    llaisapi.cpp
    llagent.cpp
    llagentaccess.cpp
    llagentbenefits.cpp
    llagentcamera.cpp
    llagentdata.cpp
    llagenthandler.cpp
    llagentlanguage.cpp
    llagentlistener.cpp
    llagentpicksinfo.cpp
    llagentpilot.cpp
    llagentui.cpp
    llagentwearables.cpp
    llanimstatelabels.cpp
    llappcorehttp.cpp
    llappearancelistener.cpp
    llappearancemgr.cpp
    llappviewer.cpp
    llappviewerlistener.cpp
    llattachmentsmgr.cpp
    llaudiosourcevo.cpp
    llautoreplace.cpp
    llavataractions.cpp
    llavatariconctrl.cpp
    llavatarlist.cpp
    llavatarlistitem.cpp
    llavatarrenderinfoaccountant.cpp
    llavatarrendernotifier.cpp
    llavatarpropertiesprocessor.cpp
    llblockedlistitem.cpp
    llblocklist.cpp
    llbox.cpp
    llbrowsernotification.cpp
    llbuycurrencyhtml.cpp
    llcallingcard.cpp
    llcefaccelinterop.cpp
    llcefsurfacereceiver.cpp
    llchannelmanager.cpp
    #llchatbar.cpp
    llchathistory.cpp
    llchatitemscontainerctrl.cpp
    llchatmsgbox.cpp
    llchiclet.cpp
    llchicletbar.cpp
    llclassifiedinfo.cpp
    llcofwearables.cpp
    llcolorswatch.cpp
    llcommanddispatcherlistener.cpp
    llcommandhandler.cpp
    llcommandlineparser.cpp
    llcommunicationchannel.cpp
    llcompilequeue.cpp
    llconfirmationmanager.cpp
    llcontrolavatar.cpp
    llconversationlog.cpp
    llconversationloglist.cpp
    llconversationloglistitem.cpp
    llconversationmodel.cpp
    llconversationview.cpp
    llcurrencyuimanager.cpp
    llcylinder.cpp
    lldateutil.cpp
    lldebugmessagebox.cpp
    lldebugview.cpp
    lldeferredsounds.cpp
    lldelayedgestureerror.cpp
    lldirpicker.cpp
    lldonotdisturbnotificationstorage.cpp
    lldndbutton.cpp
    lldrawable.cpp
    lldrawpool.cpp
    lldrawpoolalpha.cpp
    lldrawpoolavatar.cpp
    lldrawpoolbump.cpp
    lldrawpoolmaterials.cpp
    lldrawpoolpbropaque.cpp
    lldrawpoolsimple.cpp
    lldrawpoolterrain.cpp
    lldrawpooltree.cpp
    lldrawpoolwater.cpp
    lldrawpoolwaterexclusion.cpp
    lldynamictexture.cpp
    lleasymessagelogentry.cpp
    lleasymessagereader.cpp
    lleasymessagesender.cpp
    llemote.cpp
    llenvironment.cpp
    llestateinfomodel.cpp
    lleventnotifier.cpp
    lleventpoll.cpp
    llexpandabletextbox.cpp
    llexperiencelog.cpp
    llexternaleditor.cpp
    llface.cpp
    llfavoritesbar.cpp
    llfeaturemanager.cpp
    llfetchedgltfmaterial.cpp
    llfilepicker.cpp
    llfilteredwearablelist.cpp
    llfirstuse.cpp
    llflexibleobject.cpp
    llfloater360capture.cpp
    llfloaterabout.cpp
    llfloateravatarwelcomepack.cpp
    llfloaterbvhpreview.cpp
    llfloaterauction.cpp
    llfloaterautoreplacesettings.cpp
    llfloateravatarpicker.cpp
    #   llfloateravatarrendersettings.cpp
    llfloateravatartextures.cpp
    llfloaterbanduration.cpp
    llfloaterbeacons.cpp
    llfloaterbuildoptions.cpp
    llfloaterbulkpermission.cpp
    llfloaterbulkupload.cpp
    llfloaterbump.cpp
    llfloaterbuy.cpp
    llfloaterbuycontents.cpp
    llfloaterbuycurrency.cpp
    llfloaterbuycurrencyhtml.cpp
    llfloaterbuyland.cpp
    llfloatercamera.cpp
    llfloatercamerapresets.cpp
    llfloaterchangeitemthumbnail.cpp
    llfloaterchatalerts.cpp
    llfloaterchatmentionpicker.cpp
    llfloaterchatvoicevolume.cpp
    llfloaterclassified.cpp
    llfloatercolorpicker.cpp
    llfloaterconversationlog.cpp
    llfloaterconversationpreview.cpp
    llfloatercreatelandmark.cpp
    llfloaterdeleteprefpreset.cpp
    llfloaterdestinations.cpp
    llfloaterdirectory.cpp
    llfloaterdisplayname.cpp
    llfloatereditenvironmentbase.cpp
    llfloatereditextdaycycle.cpp
    llfloateremojipicker.cpp
    llfloaterenvironmentadjust.cpp
    llfloaterevent.cpp
    llfloaterexperiencepicker.cpp
    llfloaterexperienceprofile.cpp
    llfloaterexperiences.cpp
    llfloaterfixedenvironment.cpp
    llfloaterfonttest.cpp
    llfloaterforgetuser.cpp
    llfloatergesture.cpp
    llfloatergestureautocompletepicker.cpp
    llfloatergodtools.cpp
    llfloatergridstatus.cpp
    llfloatergroupbulkban.cpp
    llfloatergroupinvite.cpp
    llfloatergroups.cpp
    llfloaterhandler.cpp
    llfloaterhelpbrowser.cpp
    llfloaterhexeditor.cpp
    llfloaterhoverheight.cpp
    llfloaterhud.cpp
    llfloaterimagepreview.cpp
    llfloaterimsessiontab.cpp
    llfloaterimsession.cpp
    llfloaterimcontainer.cpp
    llfloaterinspect.cpp
    llfloaterinventorysettings.cpp
    llfloaterinventorythumbnailshelper.cpp
    llfloaterjoystick.cpp
    llfloaterlagmeter.cpp
    llfloaterland.cpp
    llfloaterlandholdings.cpp
    llfloaterlinkreplace.cpp
    llfloaterloadprefpreset.cpp
    llfloaterlocalassets.cpp
    llfloatermarketplacelistings.cpp
    llfloatermap.cpp
    llfloatermaturitydialog.cpp
    llfloatermediasettings.cpp
    llfloatermemleak.cpp
    llfloatermessagebuilder.cpp
    llfloatermessagelog.cpp
    llfloatermessagerewriter.cpp
    llfloatermodelpreview.cpp
    llfloatermodeluploadbase.cpp
    llfloatermyscripts.cpp
    llfloatermyenvironment.cpp
    llfloaternamedesc.cpp
    llfloaternewfeaturenotification.cpp
    llfloaternotificationstabbed.cpp
    llfloaterobjectweights.cpp
    llfloateropenobject.cpp
    llfloatersimplesnapshot.cpp
    llfloaterpathfindingcharacters.cpp
    llfloaterpathfindingconsole.cpp
    llfloaterpathfindinglinksets.cpp
    llfloaterpathfindingobjects.cpp
    llfloaterpay.cpp
    llfloaterperformance.cpp
    llfloaterperms.cpp
    llfloaterprofile.cpp
    llfloaterpreference.cpp
    llfloaterpreferencesgraphicsadvanced.cpp
    llfloaterpreferenceviewadvanced.cpp
    llfloaterpreviewtrash.cpp
    llfloaterprofiletexture.cpp
    llfloaterpublishclassified.cpp
    llfloaterregiondebugconsole.cpp
    llfloaterregioninfo.cpp
    llfloaterreporter.cpp
    llfloaterregionrestarting.cpp
    llfloaterregionrestartschedule.cpp
    llfloatersavecamerapreset.cpp
    llfloatersaveprefpreset.cpp
    llfloatersceneloadstats.cpp
    llfloaterscriptdebug.cpp
    llfloaterscripting.cpp
    llfloaterscriptlimits.cpp
    llfloatersellland.cpp
    llfloatersettingscolor.cpp
    llfloatersettingsdebug.cpp
    llfloatersidepanelcontainer.cpp
    llfloaterslapptest.cpp
    llfloatersnapshot.cpp
    llfloaterspellchecksettings.cpp
    llfloatertelehub.cpp
    llfloatertestinspectors.cpp
    llfloatertestlistview.cpp
    llfloatertools.cpp
    llfloatertopobjects.cpp
    llfloatertos.cpp
    llfloatertoybox.cpp
    llfloatertranslationsettings.cpp
    llfloaterurlentry.cpp
    llfloatervoicevolume.cpp
    llfloaterwebcontent.cpp
    llfloaterwhitelistentry.cpp
    llfloaterwindowsize.cpp
    llfloaterworldmap.cpp
    llfolderviewmodelinventory.cpp
    llfollowcam.cpp
    llfriendcard.cpp
    llflyoutcombobtn.cpp
    llgesturelistener.cpp
    llgesturemgr.cpp
    llgiveinventory.cpp
    llglsandbox.cpp
    llgltffolderitem.cpp
    llgltffoldermodel.cpp
    llgltfmateriallist.cpp
    llgltfmaterialpreviewmgr.cpp
    llgroupactions.cpp
    llgroupiconctrl.cpp
    llgrouplist.cpp
    llgroupmgr.cpp
    llhasheduniqueid.cpp
    llhexeditor.cpp
    llhints.cpp
    llhttpretrypolicy.cpp
    llhudeffect.cpp
    llhudeffectlookat.cpp
    llhudeffectpointat.cpp
    llhudeffecttrail.cpp
    llhudeffectblob.cpp
    llhudeffectresetskeleton.cpp
    llhudicon.cpp
    llhudmanager.cpp
    llhudnametag.cpp
    llhudobject.cpp
    llhudrender.cpp
    llhudtext.cpp
    llhudview.cpp
    llimagefiltersmanager.cpp
    llimhandler.cpp
    llimprocessing.cpp
    llimview.cpp
    llinspect.cpp
    llinspectavatar.cpp
    llinspectgroup.cpp
    llinspectobject.cpp
    llinspectremoteobject.cpp
    llinspecttexture.cpp
    llinspecttoast.cpp
    llinventorybridge.cpp
    llinventoryfilter.cpp
    llinventoryfunctions.cpp
    llinventorygallery.cpp
    llinventorygallerymenu.cpp
    llinventoryicon.cpp
    llinventoryitemslist.cpp
    llinventorylistener.cpp
    llinventorylistitem.cpp
    llinventorymodel.cpp
    llinventorymodelbackgroundfetch.cpp
    llinventoryobserver.cpp
    llinventorypanel.cpp
    lljoystickbutton.cpp
    llkeyconflict.cpp
    lllandmarkactions.cpp
    lllandmarklist.cpp
    lllivelslfile.cpp
    lllegacyatmospherics.cpp
    lllistcontextmenu.cpp
    lllistview.cpp
    lllocalbitmaps.cpp
    lllocalgltfmaterials.cpp
    lllocalmesh.cpp
    lllocalanim.cpp
    lllocalassetpaths.cpp
    lllocationhistory.cpp
    lllocationinputctrl.cpp
    lllogchat.cpp
    llloginhandler.cpp
    lllogininstance.cpp
    llmachineid.cpp
    llmacosaccessibility.cpp
    llmanip.cpp
    llmaniprotate.cpp
    llmanipscale.cpp
    llmaniptranslate.cpp
    llfloatermarketplace.cpp
    llmarketplacefunctions.cpp
    llmarketplacenotifications.cpp
    llmaterialeditor.cpp
    llmaterialmgr.cpp
    llmediactrl.cpp
    llmediadataclient.cpp
    llmenuoptionpathfindingrebakenavmesh.cpp
    llmeshrepository.cpp
    llmimetypes.cpp
    llmodelpreview.cpp
    llmorphview.cpp
    llmoveview.cpp
    llmutelist.cpp
    llnamebox.cpp
    llnameeditor.cpp
    llnamelistctrl.cpp
    llnavigationbar.cpp
    llfloaterimnearbychat.cpp
    llfloaterimnearbychathandler.cpp
    llfloaterimnearbychatlistener.cpp
    llnearbyvoicemoderation.cpp
    llnetmap.cpp
    llnotificationalerthandler.cpp
    llnotificationgrouphandler.cpp
    llnotificationhandlerutil.cpp
    llnotificationhinthandler.cpp
    llnotificationlistitem.cpp
    llnotificationlistview.cpp
    llnotificationmanager.cpp
    llnotificationofferhandler.cpp
    llnotificationscripthandler.cpp
    llnotificationstorage.cpp
    llnotificationtiphandler.cpp
    lloutfitgallery.cpp
    lloutfitslist.cpp
    lloutfitobserver.cpp
    lloutputmonitorctrl.cpp
    llpanelappearancetab.cpp
    llpanelavatar.cpp
    llpanelavatartag.cpp
    llpanelblockedlist.cpp
    llpanelclassified.cpp
    llpanelcontents.cpp
    llpaneldirbrowser.cpp
    llpaneldirclassified.cpp
    llpaneldirevents.cpp
    llpaneldirgroups.cpp
    llpaneldirland.cpp
    llpaneldirpeople.cpp
    llpaneldirplaces.cpp
    llpaneldirweb.cpp
    llpaneleditsky.cpp
    llpaneleditwater.cpp
    llpaneleditwearable.cpp
    llpanelemojicomplete.cpp
    llpanelenvironment.cpp
    llpaneleventinfo.cpp
    llpanelexperiencelisteditor.cpp
    llpanelexperiencelog.cpp
    llpanelexperiencepicker.cpp
    llpanelexperiences.cpp
    llpanelface.cpp
    llpanelgenerictip.cpp
    llpanelgroup.cpp
    llpanelgroupcreate.cpp
    llpanelgroupbulk.cpp
    llpanelgroupbulkban.cpp
    llpanelgroupexperiences.cpp
    llpanelgroupgeneral.cpp
    llpanelgroupinvite.cpp
    llpanelgrouplandmoney.cpp
    llpanelgroupnotices.cpp
    llpanelgrouproles.cpp
    llpanelhome.cpp
    llpanelland.cpp
    llpanellandaudio.cpp
    llpanellandmarkinfo.cpp
    llpanellandmarks.cpp
    llpanellandmedia.cpp
    llpanellogin.cpp
    llpanelloginlistener.cpp
    llpanelmaininventory.cpp
    llpanelmarketplaceinbox.cpp
    llpanelmarketplaceinboxinventory.cpp
    llpanelmediasettingsgeneral.cpp
    llpanelmediasettingspermissions.cpp
    llpanelmediasettingssecurity.cpp
    llpanelnearbymedia.cpp
    llpanelobject.cpp
    llpanelobjectinventory.cpp
    llpanelonlinestatus.cpp
    llpaneloutfitedit.cpp
    llpaneloutfitsinventory.cpp
    llpanelpeople.cpp
    llpanelpeoplemenus.cpp
    llpanelpermissions.cpp
    llpanelplaceinfo.cpp
    llpanelplaceprofile.cpp
    llpanelplaces.cpp
    llpanelplacestab.cpp
    llpanelpresetscamerapulldown.cpp
    llpanelpresetspulldown.cpp
    llpanelprimmediacontrols.cpp
    llpanelprofile.cpp
    llpanelprofileclassifieds.cpp
    llpanelprofilepicks.cpp
    llpanelsnapshot.cpp
    llpanelsnapshotinventory.cpp
    llpanelsnapshotlocal.cpp
    llpanelsnapshotoptions.cpp
    llpanelsnapshotpostcard.cpp
    llpanelsnapshotprofile.cpp
    llpanelteleporthistory.cpp
    llpaneltiptoast.cpp
    llpaneltopinfobar.cpp
    llpanelpulldown.cpp
    llpanelvoicedevicesettings.cpp
    llpanelvolume.cpp
    llpanelvolumepulldown.cpp
    llpanelwearing.cpp
    llparcelselection.cpp
    llparticipantlist.cpp
    llpathfindingcharacter.cpp
    llpathfindingcharacterlist.cpp
    llpathfindinglinkset.cpp
    llpathfindinglinksetlist.cpp
    llpathfindingmanager.cpp
    llpathfindingnavmesh.cpp
    llpathfindingnavmeshstatus.cpp
    llpathfindingnavmeshzone.cpp
    llpathfindingobject.cpp
    llpathfindingobjectlist.cpp
    llpathfindingpathtool.cpp
    llpbrterrainfeatures.cpp
    llperfstats.cpp
    llpersistentnotificationstorage.cpp
    llphysicsmotion.cpp
    llphysicsshapebuilderutil.cpp
    llpipelinelistener.cpp
    llplacesinventorybridge.cpp
    llplacesinventorypanel.cpp
    llplacesfolderview.cpp
    llpopupview.cpp
    llpostcard.cpp
    llprofileimagectrl.cpp
    llprofileimagepicker.cpp
    llpresetsmanager.cpp
    llpreview.cpp
    llpreviewanim.cpp
    llpreviewgesture.cpp
    llpreviewnotecard.cpp
    llpreviewsound.cpp
    llpreviewtexture.cpp
    llproductinforequest.cpp
    llprogressview.cpp
    llpublishedobjectmgr.cpp
    llrecentpeople.cpp
    llreflectionmap.cpp
    llreflectionmapmanager.cpp
    llheroprobemanager.cpp
    llregioninfomodel.cpp
    llregionposition.cpp
    llremoteparcelrequest.cpp
    llsaveoutfitcombobtn.cpp
    llscenemonitor.cpp
    llsceneview.cpp
    llscreenchannel.cpp
    llscripteditorws.cpp
    llscriptfloater.cpp
    llscrollingpanelparam.cpp
    llscrollingpanelparambase.cpp
    llsculptidsize.cpp
    llsearchableui.cpp
    llsearchcombobox.cpp
    llsearchhistory.cpp
    llsecapi.cpp
    llsechandler_basic.cpp
    llselectmgr.cpp
    llsetkeybinddialog.cpp
    llsettingspicker.cpp
    llsettingsvo.cpp
    llshareavatarhandler.cpp
    llsidepanelappearance.cpp
    llsidepanelinventory.cpp
    llsidepanelinventorysubpanel.cpp
    llsidepaneliteminfo.cpp
    llsidepaneltaskinfo.cpp
    llsidetraypanelcontainer.cpp
    llskinningutil.cpp
    llslurl.cpp
    llsnapshotlivepreview.cpp
    llspatialpartition.cpp
    llstatslistener.cpp
    llspeakers.cpp
    llspeakingindicatormanager.cpp
    llsplitbutton.cpp
    llsprite.cpp
    llstartup.cpp
    llstartuplistener.cpp
    llstatusbar.cpp
    llstylemap.cpp
    llsurface.cpp
    llsurfacepatch.cpp
    llsyntaxid.cpp
    llsyswellitem.cpp
    llsyswellwindow.cpp
    llteleporthistory.cpp
    llteleporthistorystorage.cpp
    llterrainpaintmap.cpp
    lltexturecache.cpp
    lltexturectrl.cpp
    lltexturefetch.cpp
    lltextureinfo.cpp
    lltextureinfodetails.cpp
    lltexturestats.cpp
    lltextureview.cpp
    llthumbnailctrl.cpp
    lltinygltfhelper.cpp
    lltoast.cpp
    lltoastalertpanel.cpp
    lltoastgroupnotifypanel.cpp
    lltoastimpanel.cpp
    lltoastnotifypanel.cpp
    lltoastpanel.cpp
    lltoastscripttextbox.cpp
    lltoastscriptquestion.cpp
    lltool.cpp
    lltoolbarview.cpp
    lltoolbrush.cpp
    lltoolcomp.cpp
    lltooldraganddrop.cpp
    lltoolface.cpp
    lltoolfocus.cpp
    lltoolgrab.cpp
    lltoolgun.cpp
    lltoolindividual.cpp
    lltoolmgr.cpp
    lltoolmorph.cpp
    lltoolobjpicker.cpp
    lltoolpie.cpp
    lltoolpipette.cpp
    lltoolplacer.cpp
    lltoolselect.cpp
    lltoolselectland.cpp
    lltoolselectrect.cpp
    lltracker.cpp
    lltrackpicker.cpp
    lltransientdockablefloater.cpp
    lltransientfloatermgr.cpp
    lltranslate.cpp
    lluiavatar.cpp
    lluilistener.cpp
    lluploaddialog.cpp
    llurl.cpp
    llurldispatcher.cpp
    llurldispatcherlistener.cpp
    llurlfloaterdispatchhandler.cpp
    llurlhistory.cpp
    llurllineeditorctrl.cpp
    llurlwhitelist.cpp
    llversioninfo.cpp
    #    llvvmquery.cpp
    llviewchildren.cpp
    llviewerassetstats.cpp
    llviewerassetstorage.cpp
    llviewerassettype.cpp
    llviewerassetupload.cpp
    llviewerattachmenu.cpp
    llvieweraudio.cpp
    llviewercamera.cpp
    llviewerchat.cpp
    llviewercontrol.cpp
    llviewercontrollistener.cpp
    llviewerdisplay.cpp
    llviewerdisplayname.cpp
    llviewerfloaterreg.cpp
    llviewerfoldertype.cpp
    llviewergenericmessage.cpp
    llviewergesture.cpp
    llviewerhelp.cpp
    llviewerhelputil.cpp
    llviewerhome.cpp
    llviewerinventory.cpp
    llviewerjoint.cpp
    llviewerjointattachment.cpp
    llviewerjointmesh.cpp
    llviewerjoystick.cpp
    llviewerinput.cpp
    llviewerlayer.cpp
    llviewermedia.cpp
    llviewermedia_streamingaudio.cpp
    llviewermediafocus.cpp
    llviewermenu.cpp
    llviewermenufile.cpp
    llviewermessage.cpp
    llviewernetwork.cpp
    llviewerobject.cpp
    llviewerobjectlist.cpp
    llvieweroctree.cpp
    llviewerparcelaskplay.cpp
    llviewerparcelmedia.cpp
    llviewerparcelmediaautoplay.cpp
    llviewerparcelmgr.cpp
    llviewerparceloverlay.cpp
    llviewerpartsim.cpp
    llviewerpartsource.cpp
    llviewerregion.cpp
    llviewershadermgr.cpp
    llviewerstats.cpp
    llviewerstatsrecorder.cpp
    llviewertexlayer.cpp
    llviewertexteditor.cpp
    llviewertexture.cpp
    llviewertextureanim.cpp
    llviewertexturelist.cpp
    llviewerthrottle.cpp
    llviewerwearable.cpp
    llviewerwindow.cpp
    llviewerwindowlistener.cpp
    llvisualeffect.cpp
    llvlcomposition.cpp
    llvlmanager.cpp
    llvoavatar.cpp
    llvoavatarself.cpp
    llvocache.cpp
    llvograss.cpp
    llvoicecallhandler.cpp
    llvoicechannel.cpp
    llvoiceclient.cpp
    llvoicevisualizer.cpp
    llvoicewebrtc.cpp
    llvoinventorylistener.cpp
    llvopartgroup.cpp
    llvosurfacepatch.cpp
    llvotree.cpp
    llvovolume.cpp
    llwearableitemslist.cpp
    llwearablelist.cpp
    llweb.cpp
    llwebprofile.cpp
    llwind.cpp
    llwindowlistener.cpp
    llwlhandlers.cpp
    llworld.cpp
    llworldmap.cpp
    llworldmapmessage.cpp
    llworldmipmap.cpp
    llworldmapview.cpp
    llxmlrpclistener.cpp
    llxmlrpctransaction.cpp
    lutcube.cpp
    noise.cpp
    pipeline.cpp
    rlvactions.cpp
    rlvenvironment.cpp
    rlvcommon.cpp
    rlveffects.cpp
    rlvextensions.cpp
    rlvfloaters.cpp
    rlvhandler.cpp
    rlvhelper.cpp
    rlvinventory.cpp
    rlvlocks.cpp
    rlvui.cpp
  )

  set(
    viewer_HEADERS
    ao.h
    aoengine.h
    aoset.h
    alapplinks.h
    albakeproxies.h
    alsky.h
    altextureboost.h
    alsculptcopy.h
    alassetblocklist.h
    alprobeupdateadmission.h
    alimpostorangle.h
    alriggedappearance.h
    alnativeframeplan.h
    alavatarpose.h
    alavataractions.h
    alavatargroups.h
    alchatautocomplete.h
    alchatbar.h
    alchatcommand.h
    alchattimestamp.h
    alcinematicmode.h
    alclassifieditem.h
    alcolorpopover.h
    alcolorwheelctrl.h
    alcolorwheelmodel.h
    alcurveeditorctrl.h
    alcurvemodel.h
    aldaycyclelandmarks.h
    alderenderlist.h
    aldroptarget.h
    alfarplaneoverlay.h
    almetalbenchmark.h
    alquietdiagnostics.h
    alprobereadiness.h
    alfloaterblocked.h
    alfloaterdirectory.h
    alfloaterevent.h
    alfloaterexploresounds.h
    alfloaterfeedback.h
    alfloaterfeedbackpreview.h
    alfloatergenerictext.h
    alfloatergroupprofile.h
    alfloaterlightbox.h
    almainresolutionstatus.h
    alfloaterparticleeditor.h
    alfloaterprofilelegacy.h
    alfloaterprogressview.h
    alfloaterregiontracker.h
    alfloatersceneexplorer.h
    alfloatersceneexplorerfilters.h
    alfloaterscopes.h
    alfloatertransactionlog.h
    alrenderisolation.h
    alrendersizeoverride.h
    alsafepreferencetelemetry.h
    alsceneexplorerpredicate.h
    alsnapshotcutout.h
    alscopedata.h
    alscriptanalysis.h
    alscriptanalysislane.h
    alscriptanalyzers.h
    alscriptcontentsindex.h
    alscriptcrumbsbar.h
    alscriptdiskmasters.h
    alscriptexplorermodel.h
    alscriptexplorerpane.h
    alscriptexplorertree.h
    alscriptexternaleditor.h
    alfloaterscriptpreferences.h
    alscriptinspectorpane.h
    alscriptincluderesolver.h
    alscriptinventoryindex.h
    alscriptjobqueue.h
    alscriptkeymap.h
    alscriptkeypresets.h
    alpanelscriptaliases.h
    alpanelscriptkeymap.h
    alscriptlinkbadges.h
    alscriptlinkpane.h
    alscriptlinkscripts.h
    alscriptlookup.h
    alscriptobjectcheck.h
    alscriptrecompile.h
    alscriptnavigation.h
    alscriptmodules.h
    alscriptnoticebar.h
    alscriptitemdrop.h
    alnotecardembedded.h
    alnotecardworld.h
    alscriptoutlinepane.h
    alscriptoutputpane.h
    alscriptpreprocessor.h
    alscriptproblemspane.h
    alscriptreferencespane.h
    alscriptregionusage.h
    alscriptsaveflow.h
    alscriptsearch.h
    alscriptsearchpane.h
    alscriptsnippets.h
    alscriptstudio.h
    alscriptstudioaccount.h
    alscriptstudiocaret.h
    alscriptstudiochecking.h
    alscriptstudiocommands.h
    alscriptstudiocomparepairs.h
    alscriptstudiocomparewith.h
    alscriptstudioexpandedcompare.h
    alscriptstudiodoc.h
    alscriptstudiofileio.h
    alscriptstudioglue.h
    alscriptstudiofiles.h
    alscriptstudioorphans.h
    alscriptstudiopane.h
    alscriptstudioplaces.h
    alscriptstudiohistory.h
    alscriptstudiomerging.h
    alscriptmasteradopt.h
    alscriptmasterfanout.h
    alscriptmastertoasts.h
    alscriptmasterupload.h
    alscriptstudiodiskmasters.h
    alscriptstudiomasters.h
    alscriptstudiorecovery.h
    alscriptstudioselections.h
    alrecovery.h
    alrecoverykeeper.h
    alscriptstudiosaving.h
    alscriptstudiovim.h
    alfollowednotecard.h
    alscriptstudiosnippetnotecard.h
    alscriptstudiovimrc.h
    alscriptstudioweighing.h
    alscriptstudiowords.h
    alscriptstudioanalysis.h
    alscriptstudiosaves.h
    alscriptstudioservices.h
    alscriptstudiotabs.h
    alscriptstudioviewer.h
    alscripttheme.h
    alscripttypes.h
    alscriptweightspane.h
    alscriptworkspace.h
    alterrainsurfacemaps.h
    alwatersurface.h
    altexturetable.h
    alfloaterscriptstudio.h
    alfloaterwebprofile.h
    alfloaterxuilibrary.h
    alfloaterxuistudio.h
    alviewcapture.h
    algltfmaterialretry.h
    algradehistory.h
    alhoverglow.h
    allegacynotificationwellwindow.h
    allightboxdirectory.h
    almotionpredictor.h
    almaturitypreference.h
    alteleportprogress.h
    alobjectproperties.h
    alagentlocationformat.h
    alcrashreporter.h
    alfeedback.h
    alfeedbackoutbox.h
    alpanelaomini.h
    alparceliconstrip.h
    alpanelaopulldown.h
    alpanelavatarlegacy.h
    alpanelclassified.h
    alpanelclassifiededit.h
    alpaneleventinfo.h
    alpanelmusicticker.h
    alpanelpick.h
    alpanelprofilelegacy.h
    alpanelquicksettings.h
    alpanelquicksettingspulldown.h
    alpanelradaralert.h
    alpanelsearchbase.h
    alpanelsearchclassifieds.h
    alpanelsearchevents.h
    alpanelsearchgroups.h
    alpanelsearchlandsales.h
    alpanelsearchpeople.h
    alpanelsearchplaces.h
    alpanelsearchweb.h
    alpanelstreaminfo.h
    alpickitem.h
    alpickactionpolicy.h
    alsceneexplorermodel.h
    alselectionoutline.h
    alstreaminfo.h
    altoolalign.h
    altoolscenepicker.h
    alunzip.h
    alviewermenu.h
    alwhitebalancesolver.h
    fsfloaterposer.h
    fsjointpose.h
    fsmaniprotatejoint.h
    fsmaniptranslatejoint.h
    fsposeranimator.h
    fsposestate.h
    fsposingmotion.h
    groupchatlistener.h
    gltf/asset.h
    gltf/accessor.h
    gltf/buffer_util.h
    gltf/primitive.h
    gltf/animation.h
    gltf/llgltfloader.h
    llaccountingcost.h
    llaccountingcostmanager.h
    llaisapi.h
    llagent.h
    llagentaccess.h
    llagentbenefits.h
    llagentcamera.h
    llagentdata.h
    llagentlanguage.h
    llagentlistener.h
    llagentpicksinfo.h
    llagentpilot.h
    llagentui.h
    llagentwearables.h
    llanimstatelabels.h
    llappcorehttp.h
    llappearance.h
    llappearancelistener.h
    llappearancemgr.h
    llappviewer.h
    llappviewerlistener.h
    llattachmentsmgr.h
    llaudiosourcevo.h
    llautoreplace.h
    llavataractions.h
    llavatariconctrl.h
    llavatarlist.h
    llavatarlistitem.h
    llavatarpropertiesprocessor.h
    llavatarrenderinfoaccountant.h
    llavatarrendernotifier.h
    llblockedlistitem.h
    llblocklist.h
    llbox.h
    llbuycurrencyhtml.h
    llcallingcard.h
    llcapabilityprovider.h
    llcefaccelinterop.h
    llcefsurfacereceiver.h
    llchannelmanager.h
    #llchatbar.h
    llchathistory.h
    llchatitemscontainerctrl.h
    llchatmsgbox.h
    llchiclet.h
    llchicletbar.h
    llclassifiedinfo.h
    llcofwearables.h
    llcolorswatch.h
    llcommanddispatcherlistener.h
    llcommandhandler.h
    llcommandlineparser.h
    llcommunicationchannel.h
    llcompilequeue.h
    llconfirmationmanager.h
    llcontrolavatar.h
    llconversationlog.h
    llconversationloglist.h
    llconversationloglistitem.h
    llconversationmodel.h
    llconversationview.h
    llcurrencyuimanager.h
    llcylinder.h
    lldateutil.h
    lldebugmessagebox.h
    lldebugview.h
    lldeferredsounds.h
    lldelayedgestureerror.h
    lldirpicker.h
    lldonotdisturbnotificationstorage.h
    lldndbutton.h
    lldrawable.h
    lldrawpool.h
    lldrawpoolalpha.h
    lldrawpoolavatar.h
    lldrawpoolbump.h
    lldrawpoolmaterials.h
    lldrawpoolpbropaque.h
    lldrawpoolsimple.h
    lldrawpoolterrain.h
    lldrawpooltree.h
    lldrawpoolwater.h
    lldrawpoolwaterexclusion.h
    lldynamictexture.h
    lleasymessagelogentry.h
    lleasymessagereader.h
    lleasymessagesender.h
    llemote.h
    llenvironment.h
    llestateinfomodel.h
    lleventnotifier.h
    lleventpoll.h
    llexpandabletextbox.h
    llexperiencelog.h
    llexternaleditor.h
    llface.h
    llfavoritesbar.h
    llfeaturemanager.h
    llfetchedgltfmaterial.h
    llfilepicker.h
    llsdlfiledialog.h
    llfilteredwearablelist.h
    llfirstuse.h
    llflexibleobject.h
    llfloater360capture.h
    llfloaterabout.h
    llfloateravatarwelcomepack.h
    llfloaterbvhpreview.h
    llfloaterauction.h
    llfloaterautoreplacesettings.h
    llfloateravatarpicker.h
    #   llfloateravatarrendersettings.h
    llfloateravatartextures.h
    llfloaterbanduration.h
    llfloaterbeacons.h
    llfloaterbuildoptions.h
    llfloaterbulkpermission.h
    llfloaterbulkupload.h
    llfloaterbump.h
    llfloaterbuy.h
    llfloaterbuycontents.h
    llfloaterbuycurrency.h
    llfloaterbuycurrencyhtml.h
    llfloaterbuyland.h
    llfloatercamerapresets.h
    llfloaterchangeitemthumbnail.h
    llfloaterchatalerts.h
    llfloaterchatmentionpicker.h
    llfloatercamera.h
    llfloaterchatvoicevolume.h
    llfloaterclassified.h
    llfloatercolorpicker.h
    llfloaterconversationlog.h
    llfloaterconversationpreview.h
    llfloatercreatelandmark.h
    llfloaterdeleteprefpreset.h
    llfloaterdestinations.h
    llfloaterdirectory.h
    llfloaterdisplayname.h
    llfloatereditenvironmentbase.h
    llfloatereditextdaycycle.h
    llfloateremojipicker.h
    llfloaterenvironmentadjust.h
    llfloaterevent.h
    llfloaterexperiencepicker.h
    llfloaterexperienceprofile.h
    llfloaterexperiences.h
    llfloaterfixedenvironment.h
    llfloaterfonttest.h
    llfloaterforgetuser.h
    llfloatergesture.h
    llfloatergestureautocompletepicker.h
    llfloatergodtools.h
    llfloatergridstatus.h
    llfloatergroupbulkban.h
    llfloatergroupinvite.h
    llfloatergroups.h
    llfloaterhandler.h
    llfloaterhelpbrowser.h
    llfloaterhexeditor.h
    llfloaterhoverheight.h
    llfloaterhud.h
    llfloaterimagepreview.h
    llfloaterimnearbychat.h
    llfloaterimnearbychathandler.h
    llfloaterimnearbychatlistener.h
    llfloaterimsessiontab.h
    llfloaterimsession.h
    llfloaterimcontainer.h
    llfloaterinspect.h
    llfloaterinventorysettings.h
    llfloaterinventorythumbnailshelper.h
    llfloaterjoystick.h
    llfloaterlagmeter.h
    llfloaterland.h
    llfloaterlandholdings.h
    llfloaterlinkreplace.h
    llfloaterloadprefpreset.h
    llfloaterlocalassets.h
    llfloatermap.h
    llfloatermarketplace.h
    llfloatermarketplacelistings.h
    llfloatermaturitydialog.h
    llfloatermediasettings.h
    llfloatermemleak.h
    llfloatermessagebuilder.h
    llfloatermessagelog.h
    llfloatermessagerewriter.h
    llfloatermodelpreview.h
    llfloatermodeluploadbase.h
    llfloatermyscripts.h
    llfloatermyenvironment.h
    llfloaternamedesc.h
    llfloaternewfeaturenotification.h
    llfloaternotificationstabbed.h
    llfloaterobjectweights.h
    llfloateropenobject.h
    llfloatersimplesnapshot.h
    llfloaterpathfindingcharacters.h
    llfloaterpathfindingconsole.h
    llfloaterpathfindinglinksets.h
    llfloaterpathfindingobjects.h
    llfloaterpay.h
    llfloaterperformance.h
    llfloaterperms.h
    llfloaterprofile.h
    llfloaterpreference.h
    llfloaterpreferencesgraphicsadvanced.h
    llfloaterpreferenceviewadvanced.h
    llfloaterpreviewtrash.h
    llfloaterprofiletexture.h
    llfloaterpublishclassified.h
    llfloaterregiondebugconsole.h
    llfloaterregioninfo.h
    llfloaterreporter.h
    llfloaterregionrestarting.h
    llfloaterregionrestartschedule.h
    llfloatersavecamerapreset.h
    llfloatersaveprefpreset.h
    llfloatersceneloadstats.h
    llfloaterscriptdebug.h
    llfloaterscripting.h
    llfloaterscriptlimits.h
    llfloatersellland.h
    llfloatersettingscolor.h
    llfloatersettingsdebug.h
    llfloatersidepanelcontainer.h
    llfloaterslapptest.h
    llfloatersnapshot.h
    llfloaterspellchecksettings.h
    llfloatertelehub.h
    llfloatertestinspectors.h
    llfloatertestlistview.h
    llfloatertools.h
    llfloatertopobjects.h
    llfloatertos.h
    llfloatertoybox.h
    llfloatertranslationsettings.h
    llfloaterurlentry.h
    llfloatervoicevolume.h
    llfloaterwebcontent.h
    llfloaterwhitelistentry.h
    llfloaterwindowsize.h
    llfloaterworldmap.h
    llfolderviewmodelinventory.h
    llfollowcam.h
    llfriendcard.h
    llflyoutcombobtn.h
    llgesturelistener.h
    llgesturemgr.h
    llgiveinventory.h
    llgltffolderitem.h
    llgltffoldermodel.h
    llgltfmateriallist.h
    llgltfmaterialpreviewmgr.h
    llgroupactions.h
    llgroupiconctrl.h
    llgrouplist.h
    llgroupmgr.h
    llhasheduniqueid.h
    llhexeditor.h
    llhints.h
    llhttpretrypolicy.h
    llhudeffect.h
    llhudeffectlookat.h
    llhudeffectpointat.h
    llhudeffecttrail.h
    llhudeffectblob.h
    llhudeffectresetskeleton.h
    llhudicon.h
    llhudmanager.h
    llhudnametag.h
    llhudobject.h
    llhudrender.h
    llhudtext.h
    llhudview.h
    llimagefiltersmanager.h
    llimprocessing.h
    llimview.h
    llinspect.h
    llinspectavatar.h
    llinspectgroup.h
    llinspectobject.h
    llinspectremoteobject.h
    llinspecttexture.h
    llinspecttoast.h
    llinventorybridge.h
    llinventoryfilter.h
    llinventoryfunctions.h
    llinventorygallery.h
    llinventorygallerymenu.h
    llinventoryicon.h
    llinventoryitemslist.h
    llinventorylistener.h
    llinventorylistitem.h
    llinventorymodel.h
    llinventorymodelbackgroundfetch.h
    llinventoryobserver.h
    llinventorypanel.h
    lljoystickbutton.h
    llkeyconflict.h
    lllandmarkactions.h
    lllandmarklist.h
    lllivelslfile.h
    lllightconstants.h
    lllistcontextmenu.h
    lllistview.h
    lllocalbitmaps.h
    lllocalgltfmaterials.h
    lllocalmesh.h
    lllocalanim.h
    lllocalassetpaths.h
    lllocationhistory.h
    lllocationinputctrl.h
    lllogchat.h
    llloginhandler.h
    lllogininstance.h
    llmachineid.h
    llmacosaccessibility.h
    llmanip.h
    llmaniprotate.h
    llmanipscale.h
    llmaniptranslate.h
    llmarketplacefunctions.h
    llmarketplacenotifications.h
    llmaterialeditor.h
    llmaterialmgr.h
    llmediactrl.h
    llmediadataclient.h
    llmenuoptionpathfindingrebakenavmesh.h
    llmeshrepository.h
    llmimetypes.h
    llmodelpreview.h
    llmorphview.h
    llmoveview.h
    llmutelist.h
    llnamebox.h
    llnameeditor.h
    llnamelistctrl.h
    llnavigationbar.h
    llnearbyvoicemoderation.h
    llnetmap.h
    llnotificationhandler.h
    llnotificationlistitem.h
    llnotificationlistview.h
    llnotificationmanager.h
    llnotificationstorage.h
    lloutfitgallery.h
    lloutfitslist.h
    lloutfitobserver.h
    lloutputmonitorctrl.h
    llpanelappearancetab.h
    llpanelavatar.h
    llpanelavatartag.h
    llpanelblockedlist.h
    llpanelclassified.h
    llpanelcontents.h
    llpaneldirbrowser.h
    llpaneldirclassified.h
    llpaneldirevents.h
    llpaneldirgroups.h
    llpaneldirland.h
    llpaneldirpeople.h
    llpaneldirplaces.h
    llpaneldirweb.h
    llpaneleditsky.h
    llpaneleditwater.h
    llpaneleditwearable.h
    llpanelemojicomplete.h
    llpanelenvironment.h
    llpaneleventinfo.h
    llpanelexperiencelisteditor.h
    llpanelexperiencelog.h
    llpanelexperiencepicker.h
    llpanelexperiences.h
    llpanelface.h
    llpanelgenerictip.h
    llpanelgroup.h
    llpanelgroupcreate.h
    llpanelgroupbulk.h
    llpanelgroupbulkimpl.h
    llpanelgroupbulkban.h
    llpanelgroupexperiences.h
    llpanelgroupgeneral.h
    llpanelgroupinvite.h
    llpanelgrouplandmoney.h
    llpanelgroupnotices.h
    llpanelgrouproles.h
    llpanelhome.h
    llpanelland.h
    llpanellandaudio.h
    llpanellandmarkinfo.h
    llpanellandmarks.h
    llpanellandmedia.h
    llpanellogin.h
    llpanelloginlistener.h
    llpanelmaininventory.h
    llpanelmarketplaceinbox.h
    llpanelmarketplaceinboxinventory.h
    llpanelmediasettingsgeneral.h
    llpanelmediasettingspermissions.h
    llpanelmediasettingssecurity.h
    llpanelnearbymedia.h
    llpanelobject.h
    llpanelobjectinventory.h
    llpanelonlinestatus.h
    llpaneloutfitedit.h
    llpaneloutfitsinventory.h
    llpanelpeople.h
    llpanelpeoplemenus.h
    llpanelpermissions.h
    llpanelplaceinfo.h
    llpanelplaceprofile.h
    llpanelplaces.h
    llpanelplacestab.h
    llpanelpresetscamerapulldown.h
    llpanelpresetspulldown.h
    llpanelprimmediacontrols.h
    llpanelprofile.h
    llpanelprofileclassifieds.h
    llpanelprofilepicks.h
    llpanelsnapshot.h
    llpanelteleporthistory.h
    llpaneltiptoast.h
    llpanelpulldown.h
    llpanelvoicedevicesettings.h
    llpaneltopinfobar.h
    llpanelvolume.h
    llpanelvolumepulldown.h
    llpanelwearing.h
    llparcelselection.h
    llparticipantlist.h
    llpathfindingcharacter.h
    llpathfindingcharacterlist.h
    llpathfindinglinkset.h
    llpathfindinglinksetlist.h
    llpathfindingmanager.h
    llpathfindingnavmesh.h
    llpathfindingnavmeshstatus.h
    llpathfindingnavmeshzone.h
    llpathfindingobject.h
    llpathfindingobjectlist.h
    llpathfindingpathtool.h
    llperfstats.h
    llpbrterrainfeatures.h
    llpersistentnotificationstorage.h
    llphysicsmotion.h
    llphysicsshapebuilderutil.h
    llpipelinelistener.h
    llplacesinventorybridge.h
    llplacesinventorypanel.h
    llplacesfolderview.h
    llpopupview.h
    llpostcard.h
    llprofileimagectrl.h
    llprofileimagepicker.h
    llpresetsmanager.h
    llpreview.h
    llpreviewanim.h
    llpreviewgesture.h
    llpreviewnotecard.h
    llpreviewsound.h
    llpreviewtexture.h
    llproductinforequest.h
    llprogressview.h
    llpublishedobjectmgr.h
    llrecentpeople.h
    llreflectionmap.h
    llreflectionmapmanager.h
    llheroprobemanager.h
    llhero_uniforms_native.inl
    llregioninfomodel.h
    llregionposition.h
    llremoteparcelrequest.h
    llresourcedata.h
    llrootview.h
    llsaveoutfitcombobtn.h
    llscenemonitor.h
    llsceneview.h
    llscreenchannel.h
    llscripteditorws.h
    llscriptfloater.h
    llscriptruntimeperms.h
    llscrollingpanelparam.h
    llscrollingpanelparambase.h
    llsculptidsize.h
    llsearchableui.h
    llsearchcombobox.h
    llsearchhistory.h
    llsecapi.h
    llsechandler_basic.h
    llselectmgr.h
    llsetkeybinddialog.h
    llsettingspicker.h
    llsettingsvo.h
    llsidepanelappearance.h
    llsidepanelinventory.h
    llsidepanelinventorysubpanel.h
    llsidepaneliteminfo.h
    llsidepaneltaskinfo.h
    llsidetraypanelcontainer.h
    llskinningutil.h
    llslurl.h
    llsnapshotlivepreview.h
    llsnapshotmodel.h
    llspatialpartition.h
    llstatslistener.h
    llspeakers.h
    llspeakingindicatormanager.h
    llsplitbutton.h
    llsprite.h
    llstartup.h
    llstartuplistener.h
    llstatusbar.h
    llstylemap.h
    llsurface.h
    llsurfacepatch.h
    llsyntaxid.h
    llsyswellitem.h
    llsyswellwindow.h
    lltable.h
    llteleporthistory.h
    llteleporthistorystorage.h
    llterrainpaintmap.h
    lltexturecache.h
    lltexturectrl.h
    lltexturefetch.h
    lltextureinfo.h
    lltextureinfodetails.h
    lltexturestats.h
    lltextureview.h
    llthumbnailctrl.h
    lltinygltfhelper.h
    lltoast.h
    lltoastalertpanel.h
    lltoastgroupnotifypanel.h
    lltoastimpanel.h
    lltoastnotifypanel.h
    lltoastpanel.h
    lltoastscripttextbox.h
    lltoastscriptquestion.h
    lltool.h
    lltoolbarview.h
    lltoolbrush.h
    lltoolcomp.h
    lltooldraganddrop.h
    lltoolface.h
    lltoolfocus.h
    lltoolgrab.h
    lltoolgun.h
    lltoolindividual.h
    lltoolmgr.h
    lltoolmorph.h
    lltoolobjpicker.h
    lltoolpie.h
    lltoolpipette.h
    lltoolplacer.h
    lltoolselect.h
    lltoolselectland.h
    lltoolselectrect.h
    lltracker.h
    lltrackpicker.h
    lltransientdockablefloater.h
    lltransientfloatermgr.h
    lltranslate.h
    lluiconstants.h
    lluiavatar.h
    lluilistener.h
    lluploaddialog.h
    lluploadfloaterobservers.h
    llurl.h
    llurldispatcher.h
    llurldispatcherlistener.h
    llurlfloaterdispatchhandler.h
    llurlhistory.h
    llurllineeditorctrl.h
    llurlwhitelist.h
    llversioninfo.h
    #    llvvmquery.h
    llviewchildren.h
    llviewerassetstats.h
    llviewerassetstorage.h
    llviewerassettype.h
    llviewerassetupload.h
    llviewerattachmenu.h
    llvieweraudio.h
    llviewercamera.h
    llviewerchat.h
    llviewercontrol.h
    llviewercontrollistener.h
    llviewerdisplay.h
    llviewerdisplayname.h
    llviewerfloaterreg.h
    llviewerfoldertype.h
    llviewergenericmessage.h
    llviewergesture.h
    llviewerhelp.h
    llviewerhome.h
    llviewerinventory.h
    llviewerjoint.h
    llviewerjointattachment.h
    llviewerjointmesh.h
    llviewerjoystick.h
    llviewerinput.h
    llviewerlayer.h
    llviewermedia.h
    llviewermediafocus.h
    llviewermediaobserver.h
    llviewermenu.h
    llviewermenufile.h
    llviewermessage.h
    llviewernetwork.h
    llviewerobject.h
    llviewerobjectlist.h
    llvieweroctree.h
    llviewerparcelaskplay.h
    llviewerparcelmedia.h
    llviewerparcelmediaautoplay.h
    llviewerparcelmgr.h
    llviewerparceloverlay.h
    llviewerpartsim.h
    llviewerpartsource.h
    llviewerprecompiledheaders.h
    llviewerregion.h
    llviewershadermgr.h
    llviewerstats.h
    llviewerstatsrecorder.h
    llviewertexlayer.h
    llviewertexteditor.h
    llviewertexture.h
    llviewertextureanim.h
    llviewertexturelist.h
    llviewerthrottle.h
    llviewerwearable.h
    llviewerwindow.h
    llviewerwindowlistener.h
    llvisualeffect.h
    llvlcomposition.h
    llvlmanager.h
    llvoavatar.h
    llvoavatar_attachment_visibility.inl
    llvoavatarself.h
    llvocache.h
    llvograss.h
    llvoicechannel.h
    llvoiceclient.h
    llvoicevisualizer.h
    llvoicewebrtc.h
    llvoinventorylistener.h
    llvopartgroup.h
    llvosurfacepatch.h
    llvotree.h
    llvovolume.h
    llwearableitemslist.h
    llwearablelist.h
    llweb.h
    llwebprofile.h
    llwind.h
    llwindowlistener.h
    llwlhandlers.h
    llworld.h
    llworldmap.h
    llworldmapmessage.h
    llworldmipmap.h
    llworldmapview.h
    llxmlrpclistener.h
    llxmlrpctransaction.h
    lutcube.h
    noise.h
    pipeline.h
    pipeline_sun_shadow_projection_native.inl
    pipeline_lens_config.inl
    pipeline_finalize_config.inl
    pipeline_highlight_native.inl
    pipeline_hud_debug_native.inl
    pipeline_buffer_publication_native.inl
    pipeline_source_policy_native.inl
    pipeline_producer_recipe_native.inl
    pipeline_producer_source_drain_native.inl
    pipeline_producer_capability_native.inl
    pipeline_hero_capture_readiness_native.inl
    pipeline_snapshot_incomplete_native.inl
    pipeline_zero_lighting_inputs_native.inl
    pipeline_frame_product_reset_native.inl
    pipeline_lighting_batch_settlement_native.inl
    pipeline_local_lighting_result_native.inl
    pipeline_projector_lighting_result_native.inl
    pipeline_base_lighting_dispatch_native.inl
    pipeline_tree_capture_native.inl
    pipeline_shadow_terrain_preflight_native.inl
    pipeline_shadow_terrain_preflight_types_native.inl
    alterrainsurfacemaps_readiness_native.inl
    pipeline_shadow_membership_native.inl
    light_screen_rect_native.inl
    llreflectionmapmanager_config.inl
    dynamic_texture_native.inl
    image_preview_native.inl
    model_preview_native.inl
    model_preview_publication_native.inl
    animation_preview_native.inl
    appearance_hint_native.inl
    gltf_preview_native.inl
    texlayer_preview_native.inl
    rlvactions.h
    rlvcommon.h
    rlvdefines.h
    rlveffects.h
    rlvenvironment.h
    rlvextensions.h
    rlvfloaters.h
    rlvhandler.h
    rlvhelper.h
    rlvinventory.h
    rlvlocks.h
    rlvmodifiers.h
    rlvui.h
    roles_constants.h
  )

  # Discord rich presence, over the SDK from the private registry.
  if(AL_USE_DISCORD)
    list(APPEND viewer_SOURCES aldiscordmanager.cpp)
    list(APPEND viewer_HEADERS aldiscordmanager.h)
  endif()

  # The version as one line, for the hosted build's metadata and the
  # attribution. It is written only when it changes, so its time says when
  # the version last did.
  file(
    CONFIGURE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/viewer_version.txt"
    CONTENT "${VIEWER_SHORT_VERSION}.${VIEWER_VERSION_REVISION}\n"
    @ONLY
  )

  if(DARWIN)
    list(APPEND viewer_SOURCES llvelopack.cpp)
    list(APPEND viewer_HEADERS llvelopack.h)

    # The crash reporter's body, where its SDK is.
    if(AL_USE_SENTRY)
      list(APPEND viewer_SOURCES alcrashreporter_cocoa.mm)
    endif()

    # Add resource files to the project.
    set(
      viewer_RESOURCE_FILES
      # CMake doesn't seem to support Xcode language variants well just yet
      English.lproj/InfoPlist.strings
      English.lproj/language.txt
      German.lproj/language.txt
      Japanese.lproj/language.txt
      Korean.lproj/language.txt
    )

    list(APPEND viewer_SOURCES llappviewersdl.cpp)
    list(APPEND viewer_HEADERS llappviewersdl.h)
    list(APPEND viewer_RESOURCE_FILES Info-AlchemySDL.plist)

    set_source_files_properties(llappviewersdl.cpp PROPERTIES LANGUAGE OBJCXX)

    # Preserved for possible build option to fall back to native macos filepicker
    # list(APPEND viewer_SOURCES llfilepicker_mac.mm)
    # list(APPEND viewer_HEADERS llfilepicker_mac.h)

    # set_source_files_properties(
    #   llfilepicker_mac.mm
    #   PROPERTIES
    #   SKIP_PRECOMPILE_HEADERS TRUE
    # )

    source_group("Resources" FILES ${viewer_RESOURCE_FILES})
  endif()

  if(LINUX)
    list(APPEND viewer_SOURCES llappviewersdl.cpp llvelopack.cpp)
    list(APPEND viewer_HEADERS llappviewersdl.h llvelopack.h)
  endif()

  # The crash reporter's body, where its SDK is.
  if(AL_USE_SENTRY AND NOT DARWIN)
    list(APPEND viewer_SOURCES alcrashreporter_native.cpp)
  endif()

  if(WINDOWS)
    list(APPEND viewer_SOURCES llappviewerwin32.cpp llvelopack.cpp llwindebug.cpp)

    list(APPEND viewer_HEADERS llappviewerwin32.h llvelopack.h llwindebug.h)

    if(AL_USE_SDL_WINDOW)
      # Unified SDL main-callbacks entry point shared with Linux/macOS.
      # llappviewerwin32's native wWinMain is compiled out (LL_SDL_WINDOW);
      # SDL_AppInit instantiates LLAppViewerWin32 to keep the Win32
      # platform overrides.
      list(APPEND viewer_SOURCES llappviewersdl.cpp)
      list(APPEND viewer_HEADERS llappviewersdl.h)
    endif()

    # What viewerRes.rc reads. Listed for the IDE; the .rc itself is the
    # build input.
    set(
      viewer_RESOURCE_FILES
      res/arrow.cur
      res/arrowcop.cur
      res/arrowcopmulti.cur
      res/arrowdrag.cur
      res/circleandline.cur
      res/icon1.ico
      res/llarrow.cur
      res/llarrowdrag.cur
      res/llarrowdragmulti.cur
      res/llarrowlocked.cur
      res/llgrablocked.cur
      res/llno.cur
      res/llnolocked.cur
      res/lltoolcamera.cur
      res/lltoolcreate.cur
      res/lltoolfocus.cur
      res/lltoolgrab.cur
      res/lltoolland.cur
      res/lltoolpan.cur
      res/lltoolpathfinding.cur
      res/lltoolpathfindingpathend.cur
      res/lltoolpathfindingpathendadd.cur
      res/lltoolpathfindingpathstart.cur
      res/lltoolpathfindingpathstartadd.cur
      res/lltoolpipette.cur
      res/lltoolrotate.cur
      res/lltoolscale.cur
      res/lltooltranslate.cur
      res/lltoolzoomin.cur
      res/lltoolzoomout.cur
      res/ll_icon.ico
      res/resource.h
      res/toolpickobject.cur
      res/toolpickobject2.cur
      res/toolpickobject3.cur
      res/toolpipette.cur
      res/toolbuy.cur
      res/toolopen.cur
      res/toolsit.cur
    )

    configure_file(
      ${CMAKE_CURRENT_SOURCE_DIR}/res/viewerRes.rc
      ${CMAKE_CURRENT_BINARY_DIR}/viewerRes.rc
    )
    set_source_files_properties(
      ${CMAKE_CURRENT_BINARY_DIR}/viewerRes.rc
      PROPERTIES COMPILE_FLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}/res"
    )
    list(APPEND viewer_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/viewerRes.rc)

    source_group(
      "Resource Files"
      FILES ${CMAKE_CURRENT_BINARY_DIR}/viewerRes.rc ${viewer_RESOURCE_FILES}
    )

    # Declares the viewer compatible with Windows 10, which the version query
    # needs to answer truthfully.
    list(APPEND viewer_SOURCES windows.manifest)
  endif()

  # Add the xui files. This is handy for searching for xui elements
  # from within the IDE.
  file(GLOB_RECURSE viewer_XUI_FILES LIST_DIRECTORIES FALSE ${CMAKE_CURRENT_SOURCE_DIR}/skins/*.xml)
  source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/skins PREFIX "XUI Files" FILES ${viewer_XUI_FILES})

  # note that the scripts which publish these files are sensitive to the file
  # extensions. Be cautious about adding new file types here.
  set(
    viewer_APPSETTINGS_FILES
    app_settings/anim.ini
    app_settings/autoreplace.xml
    app_settings/cmd_line.xml
    app_settings/commands.xml
    app_settings/emoji_groups.xml
    app_settings/foldertypes.xml
    app_settings/grass.xml
    app_settings/ignorable_dialogs.xml
    app_settings/key_bindings.xml
    app_settings/logcontrol.xml
    app_settings/settings.xml
    app_settings/settings_alchemy.xml
    app_settings/settings_crash_behavior.xml
    app_settings/settings_files.xml
    app_settings/settings_per_account.xml
    app_settings/settings_per_account_alchemy.xml
    app_settings/std_bump.ini
    app_settings/toolbars.xml
    app_settings/trees.xml
    app_settings/viewerart.xml
    app_settings/message.xml
    ${SCRIPTS_DIR}/messages/message_template.msg
    featuretable.txt
    featuretable_mac.txt
    featuretable_linux.txt
  )

  source_group("App Settings" FILES ${viewer_APPSETTINGS_FILES})

  set(
    viewer_CHARACTER_FILES
    character/attentions.xml
    character/attentionsN.xml
    character/avatar_lad.xml
    character/avatar_skeleton.xml
    character/genepool.xml
  )

  source_group("Character File" FILES ${viewer_CHARACTER_FILES})

  # What the viewer loads at run time, kept in the IDE beside the code. None
  # of it is compiled, so it hangs off its own target and the viewer's project
  # holds only what the compiler and linker consume.
  add_custom_target(
    ${AL_VIEWER_BINARY_NAME}-resources
    SOURCES
      ${viewer_XUI_FILES}
      ${viewer_APPSETTINGS_FILES}
      ${viewer_CHARACTER_FILES}
      ${viewer_RESOURCE_FILES}
  )

  add_executable(${AL_VIEWER_BINARY_NAME} WIN32 MACOSX_BUNDLE)

  target_sources(${AL_VIEWER_BINARY_NAME} PRIVATE ${viewer_SOURCES} ${viewer_HEADERS})

  check_message_template(${AL_VIEWER_BINARY_NAME})

  target_include_directories(${AL_VIEWER_BINARY_NAME} PUBLIC ${CMAKE_CURRENT_BINARY_DIR})

  target_precompile_headers(${AL_VIEWER_BINARY_NAME} PRIVATE llviewerprecompiledheaders.h)

  target_link_libraries(
    ${AL_VIEWER_BINARY_NAME}
    PRIVATE
      al::flags
      alrender
      alscript
      llaudio
      llcharacter
      llimage
      llinventory
      llmessage
      llplugin
      llprimitive
      llrender
      llui
      llfilesystem
      llwindow
      llxml
      llmath
      llcorehttp
      llcommon
      lllogin
      llappearance
      ll::sentry
      ll::ndof
      ll::tracy
      ll::openxr
      ll::discord_sdk
      ll::nvapi
      ll::tinygltf
      ll::tinyexr
      ll::minizip
      ll::pugixml
      ll::velopack
      ll::webrtc
  )

  if(DARWIN)
    # Translation is Swift-only. An isolated archive keeps C/C++ al::flags
    # out of swiftc; all frameworks and Swift runtimes remain system supplied.
    execute_process(COMMAND xcrun --find swiftc OUTPUT_VARIABLE al_im_swiftc
      OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND xcrun --sdk macosx --show-sdk-path OUTPUT_VARIABLE al_im_sdk
      OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    get_filename_component(al_im_swift_bin "${al_im_swiftc}" DIRECTORY)
    set(al_im_swift_runtime "${al_im_swift_bin}/../lib/swift/macosx")
    set(al_im_translation_archive "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/libalnativeimtranslation.a")
    add_custom_command(OUTPUT "${al_im_translation_archive}"
      COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>"
      COMMAND "${al_im_swiftc}" -parse-as-library -swift-version 5
        -target arm64-apple-macosx26.0 -sdk "${al_im_sdk}" -O -g
        -emit-library -static -module-name AlchemyNativeIMTranslation
        "${CMAKE_CURRENT_SOURCE_DIR}/alnativeimtranslation.swift" -o "${al_im_translation_archive}"
      DEPENDS alnativeimtranslation.swift alnativeimtranslation.h VERBATIM)
    add_custom_target(alnativeimtranslation DEPENDS "${al_im_translation_archive}")
    add_dependencies(${AL_VIEWER_BINARY_NAME} alnativeimtranslation)
    find_library(IOSURFACE_FRAMEWORK IOSurface)
    find_library(COREGRAPHICS_FRAMEWORK CoreGraphics)
    target_link_libraries(
      ${AL_VIEWER_BINARY_NAME}
      PRIVATE almetal "${al_im_translation_archive}" ${IOSURFACE_FRAMEWORK} ${COREGRAPHICS_FRAMEWORK}
        "-L${al_im_swift_runtime}" "-L/usr/lib/swift" "-Wl,-rpath,/usr/lib/swift"
        "-framework AppKit" "-framework SwiftUI" "-framework Translation" "-framework NaturalLanguage"
    )
  endif()

  # The media plugins are built before the viewer so the staging step after
  # the viewer's link can install them.
  add_custom_target(
    copy_input_dependencies
    DEPENDS
      $<TARGET_NAME_IF_EXISTS:media_plugin_cef>
      $<TARGET_NAME_IF_EXISTS:media_plugin_gstreamer10>
      $<$<CONFIG:OptDebug,RelWithDebInfo,Release>:$<TARGET_NAME_IF_EXISTS:media_plugin_libvlc>>
      $<TARGET_NAME_IF_EXISTS:media_plugin_example>
  )
  add_dependencies(${AL_VIEWER_BINARY_NAME} copy_input_dependencies)

  # The About floater names the LibVLC the VLC plugin was built with, where
  # it was built; Linux plays media with GStreamer and has no VLC by default.
  if(AL_BUILD_VLC_PLUGIN)
    set_property(SOURCE llappviewer.cpp APPEND PROPERTY COMPILE_DEFINITIONS LL_LIBVLC=1)
  endif()

  # Resolve the channel's application/package identity before configuring
  # platform bundle metadata. ViewerInstall also owns the install rules, but
  # its channel-derived AL_APP_ID is needed by the macOS Info.plist here.
  include(ViewerInstall)

  if(WINDOWS)
    target_link_libraries(${AL_VIEWER_BINARY_NAME} PRIVATE d3d11 dxgi)

    string(TOLOWER ${AL_CHANNEL} channel_lower)
    if(channel_lower MATCHES "^alchemy release")
      set(OUTPUT_BINARY_NAME "AlchemyViewer")
    else()
      set(OUTPUT_BINARY_NAME "${AL_CHANNEL_ONEWORD}")
    endif()

    set_target_properties(
      ${AL_VIEWER_BINARY_NAME}
      PROPERTIES
        OUTPUT_NAME "${OUTPUT_BINARY_NAME}"
        RUNTIME_OUTPUT_DIRECTORY ${VIEWER_STAGING_DIR}
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
  elseif(DARWIN)
    # The MACOSX_BUNDLE_* variables are what Info-AlchemySDL.plist, named
    # below as the bundle's Info.plist template, is configured with.
    set(product "${AL_CHANNEL}")
    set(MACOSX_EXECUTABLE_NAME "${AL_CHANNEL}")
    set(MACOSX_BUNDLE_INFO_STRING "${AL_CHANNEL}")
    set(MACOSX_BUNDLE_ICON_FILE "alchemy.icns")
    set(MACOSX_BUNDLE_GUI_IDENTIFIER "${AL_APP_ID}")
    string(REPLACE "_" "-" MACOSX_BUNDLE_GUI_IDENTIFIER "${MACOSX_BUNDLE_GUI_IDENTIFIER}")
    set(MACOSX_BUNDLE_SLURL_SCHEME "secondlife")
    set(MACOSX_BUNDLE_GRID_URL_SCHEME "x-grid-location-info")
    set(MACOSX_BUNDLE_DOCUMENT_TYPES_KEY "CFBundleDocumentTypes")
    if(NOT AL_CHANNEL_TYPE STREQUAL "release")
      # Registering an isolated development build must not take ownership of
      # the release viewer's URL handler merely because LaunchServices saw
      # the bundle. It does not register a document handler at all: besides
      # avoiding a release-file association, that prevents AppKit's document
      # controller from intercepting positional arguments to direct test
      # launches. al_linux_words is the normalized channel suffix produced
      # alongside AL_APP_ID (for example, metal-development).
      set(MACOSX_BUNDLE_SLURL_SCHEME "secondlife-${al_linux_words}")
      set(MACOSX_BUNDLE_GRID_URL_SCHEME "x-grid-location-info-${al_linux_words}")
      set(MACOSX_BUNDLE_DOCUMENT_TYPES_KEY "AlchemyDisabledDocumentTypes")
    endif()
    set(
      MACOSX_BUNDLE_LONG_VERSION_STRING
      "${AL_CHANNEL} ${VIEWER_SHORT_VERSION}.${VIEWER_VERSION_REVISION}"
    )
    set(MACOSX_BUNDLE_BUNDLE_NAME "Alchemy")
    set(MACOSX_BUNDLE_SHORT_VERSION_STRING "${VIEWER_SHORT_VERSION}.${VIEWER_VERSION_REVISION}")
    set(
      MACOSX_BUNDLE_BUNDLE_VERSION
      "${VIEWER_SHORT_VERSION}${VIEWER_MACOSX_PHASE}${VIEWER_VERSION_REVISION}"
    )
    set(MACOSX_BUNDLE_COPYRIGHT "Copyright © 2013-2026 Alchemy Development Group")

    set_target_properties(
      ${AL_VIEWER_BINARY_NAME}
      PROPERTIES
        OUTPUT_NAME "${product}"
        RUNTIME_OUTPUT_DIRECTORY ${VIEWER_STAGING_DIR}
        # From Contents/MacOS/Alchemy, look in Contents/Frameworks
        BUILD_WITH_INSTALL_RPATH 1
        INSTALL_RPATH "@executable_path/../Frameworks"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info-AlchemySDL.plist"
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "${MACOSX_BUNDLE_GUI_IDENTIFIER}"
    )
    # CMake configures Info.plist directly in the staged bundle. Ninja does
    # not otherwise consider that configured file part of the executable's
    # link edge, so a metadata-only reconfigure can invalidate the existing
    # signature without re-running the post-build staging/signing step.
    set_property(
      TARGET ${AL_VIEWER_BINARY_NAME}
      APPEND PROPERTY LINK_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/Info-AlchemySDL.plist"
        "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt"
    )

    target_link_libraries(${AL_VIEWER_BINARY_NAME} PRIVATE llphysicsextensionsos)

    # The bundle's localised strings carry the version.
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/English.lproj/InfoPlist.strings" infoplist_strings)
    string(
      REPLACE "%%VERSION%%"
      "${VIEWER_SHORT_VERSION}.${VIEWER_VERSION_REVISION}"
      infoplist_strings
      "${infoplist_strings}"
    )
    file(
      CONFIGURE
      OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/InfoPlist.strings"
      CONTENT "${infoplist_strings}"
      @ONLY
    )
  elseif(LINUX)
    set_target_properties(
      ${AL_VIEWER_BINARY_NAME}
      PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${VIEWER_STAGING_DIR}/bin/
    )
  endif()

  # The files generated for the package: the contributor and supporter lists
  # the About floater shows, the settings an installation is built with, and
  # the build description the crash reporter reads.
  include(ContributorNames)
  al_contributor_names(
    "${INDRA_SOURCE_DIR}/../doc/contributions.txt"
    "${CMAKE_CURRENT_BINARY_DIR}/contributors.txt"
  )
  al_contributor_names(
    "${INDRA_SOURCE_DIR}/../doc/supporters.txt"
    "${CMAKE_CURRENT_BINARY_DIR}/supporters.txt"
  )

  # The third-party attribution, from what vcpkg installed and the table of
  # what it cannot know. It is regenerated when the installed set, the table,
  # the generator or the version changes, and the viewer's build waits for
  # it. The version is read from viewer_version.txt, not passed: the revision
  # moves with every commit, and on the command line it would rewrite the
  # project file of this target on each reconfigure.
  get_cmake_property(cache_variables CACHE_VARIABLES)
  set(al_enabled_options "")
  foreach(variable IN LISTS cache_variables)
    if(variable MATCHES "^AL_")
      get_property(type CACHE ${variable} PROPERTY TYPE)
      if(type STREQUAL "BOOL" AND ${variable})
        list(APPEND al_enabled_options ${variable})
      endif()
    endif()
  endforeach()
  list(JOIN al_enabled_options "," al_enabled_options)
  set(al_attribution_table "${INDRA_SOURCE_DIR}/cmake/attribution.json")
  set(al_attribution_script "${INDRA_SOURCE_DIR}/cmake/Attribution.cmake")
  add_custom_command(
    OUTPUT
      "${CMAKE_CURRENT_BINARY_DIR}/packages-info.txt"
      "${CMAKE_CURRENT_BINARY_DIR}/licenses.txt"
    COMMAND
      ${CMAKE_COMMAND} -DVCPKG_STATUS=${VCPKG_INSTALLED_DIR}/vcpkg/status
      -DVCPKG_SHARE=${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share
      -DTRIPLET=${VCPKG_TARGET_TRIPLET} -DTABLE=${al_attribution_table}
      -DSOURCE_DIR=${INDRA_SOURCE_DIR} -DCHANNEL=${AL_CHANNEL}
      -DVERSION_FILE=${CMAKE_CURRENT_BINARY_DIR}/viewer_version.txt -DENABLED=${al_enabled_options}
      -DOUTPUT_INFO=${CMAKE_CURRENT_BINARY_DIR}/packages-info.txt
      -DOUTPUT_LICENSES=${CMAKE_CURRENT_BINARY_DIR}/licenses.txt -P ${al_attribution_script}
    DEPENDS
      "${VCPKG_INSTALLED_DIR}/vcpkg/status"
      "${CMAKE_CURRENT_BINARY_DIR}/viewer_version.txt"
      "${al_attribution_table}"
      "${al_attribution_script}"
    COMMENT "Writing packages-info.txt and licenses.txt from the installed ports"
    VERBATIM
  )
  add_custom_target(
    attribution
    DEPENDS
      "${CMAKE_CURRENT_BINARY_DIR}/packages-info.txt"
      "${CMAKE_CURRENT_BINARY_DIR}/licenses.txt"
  )
  add_dependencies(${AL_VIEWER_BINARY_NAME} attribution)

  set(al_sourceid_default "")
  if(DEFINED ENV{sourceid})
    set(al_sourceid_default "$ENV{sourceid}")
  endif()
  set(
    AL_SOURCEID
    "${al_sourceid_default}"
    CACHE STRING
    "Referring agency recorded in settings_install.xml"
  )
  set(settings_install "")
  if(AL_SOURCEID)
    string(
      APPEND settings_install
      "  <key>sourceid</key>
  <map>
    <key>Comment</key>
    <string>Identify referring agency to Linden web servers</string>
    <key>Persist</key>
    <integer>1</integer>
    <key>Type</key>
    <string>String</string>
    <key>Value</key>
    <string>${AL_SOURCEID}</string>
  </map>
"
    )
  endif()
  if(NOT AL_GRID MATCHES "^(|default|agni)$")
    string(
      APPEND settings_install
      "  <key>CmdLineGridChoice</key>
  <map>
    <key>Comment</key>
    <string>Default grid</string>
    <key>Persist</key>
    <integer>0</integer>
    <key>Type</key>
    <string>String</string>
    <key>Value</key>
    <string>${AL_GRID}</string>
  </map>
"
    )
  endif()
  file(
    CONFIGURE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/settings_install.xml"
    CONTENT
      "<?xml version=\"1.0\" ?>
<llsd>
<map>
${settings_install}</map>
</llsd>
"
    @ONLY
  )

  set(build_data_extra "")
  if(WINDOWS)
    set(build_data_platform win)
    string(
      APPEND build_data_extra
      ", \"Executable\": \"${OUTPUT_BINARY_NAME}.exe\", \"AppName\": \"${AL_APP_NAME}\""
    )
  elseif(DARWIN)
    set(build_data_platform mac)
    string(APPEND build_data_extra ", \"Bundle Id\": \"${MACOSX_BUNDLE_GUI_IDENTIFIER}\"")
  else()
    set(build_data_platform lnx)
  endif()
  file(
    CONFIGURE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/build_data.json"
    CONTENT
      "{\"Type\": \"viewer\", \"Version\": \"${VIEWER_SHORT_VERSION}.${VIEWER_VERSION_REVISION}\", \"Channel Base\": \"Alchemy\", \"Channel\": \"${AL_CHANNEL}\", \"Platform\": \"${build_data_platform}\", \"Address Size\": ${ADDRESS_SIZE}, \"Update Service\": \"https://update.secondlife.com/update\"${build_data_extra}}
"
    @ONLY
  )

  # The archive of the installed tree, and the Velopack step.
  include(ViewerPackage)

  # After every link, stage the tree the viewer runs from: the install rules
  # applied to the build directory the viewer already sits in. The install's
  # manifest, which the next install anywhere overwrites, is kept per
  # configuration as the list of what ships.
  set(staged_manifest "${CMAKE_CURRENT_BINARY_DIR}/install_manifest_staged_$<CONFIG>.txt")
  add_custom_command(
    TARGET ${AL_VIEWER_BINARY_NAME}
    POST_BUILD
    COMMAND
      ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --config $<CONFIG> --prefix
      ${VIEWER_STAGING_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/install_manifest.txt ${staged_manifest}
    COMMENT "Staging the viewer into ${VIEWER_STAGING_DIR}"
    VERBATIM
  )

  # The symbol store (ViewerSymbols.cmake): every binary in the staged tree
  # with its debug information beside it, which Sentry symbolicates crash
  # reports with and a debugger reads a shipped build with. Made on request
  # rather than by every build.
  if(WINDOWS)
    cmake_path(GET CMAKE_LINKER PARENT_PATH linker_dir)
    find_program(DUMPBIN_PROGRAM dumpbin HINTS "${linker_dir}")
    set(
      symbols_options
      -DAL_SYMBOLS_FORMAT=pe
      "-DAL_SYMBOLS_DUMPBIN=${DUMPBIN_PROGRAM}"
      "-DAL_SYMBOLS_VCPKG=${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}"
    )
  elseif(DARWIN)
    find_program(DSYMUTIL_PROGRAM dsymutil)
    set(symbols_options -DAL_SYMBOLS_FORMAT=macho "-DAL_SYMBOLS_DSYMUTIL=${DSYMUTIL_PROGRAM}")
  else()
    set(
      symbols_options
      -DAL_SYMBOLS_FORMAT=elf
      "-DAL_SYMBOLS_OBJCOPY=${CMAKE_OBJCOPY}"
      "-DAL_SYMBOLS_READELF=${CMAKE_READELF}"
    )
  endif()
  add_custom_target(
    symbols
    COMMAND
      ${CMAKE_COMMAND} ${symbols_options} "-DAL_SYMBOLS_MANIFEST=${staged_manifest}"
      "-DAL_SYMBOLS_VIEWER=$<TARGET_FILE:${AL_VIEWER_BINARY_NAME}>"
      "-DAL_SYMBOLS_PREFIX=${VIEWER_STAGING_DIR}" "-DAL_SYMBOLS_DIR=${SYMBOLS_DIR}" -P
      "${INDRA_SOURCE_DIR}/cmake/ViewerSymbols.cmake"
    COMMENT "Making the symbol store in ${SYMBOLS_DIR}"
    VERBATIM
  )
  add_dependencies(symbols ${AL_VIEWER_BINARY_NAME})
elseif(AL_BUILD_TESTS)
  # Create a dummy executable for test projects to generate against when viewer build is disabled
  add_executable(${AL_VIEWER_BINARY_NAME} cmake_dummy.cpp)
  target_link_libraries(${AL_VIEWER_BINARY_NAME} PRIVATE al::flags)
  target_include_directories(${AL_VIEWER_BINARY_NAME} PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
endif()

if(AL_BUILD_TESTS)
  add_executable(alnativeimtranslationpolicy_test tests/alnativeimtranslationpolicy_test.cpp)
  target_link_libraries(alnativeimtranslationpolicy_test PRIVATE al::flags)
  add_test(NAME newview/native_im_translation_policy COMMAND alnativeimtranslationpolicy_test)
  if(TARGET alnativeimtranslation)
    add_executable(alnativeimtranslation_test tests/alnativeimtranslation_test.mm)
    set_source_files_properties(tests/alnativeimtranslation_test.mm PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    target_include_directories(alnativeimtranslation_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_dependencies(alnativeimtranslation_test alnativeimtranslation)
    target_link_libraries(alnativeimtranslation_test PRIVATE al::flags "${al_im_translation_archive}"
      "-L${al_im_swift_runtime}" "-L/usr/lib/swift" "-Wl,-rpath,/usr/lib/swift"
      "-framework AppKit" "-framework SwiftUI" "-framework Translation" "-framework NaturalLanguage")
    add_test(NAME newview/native_im_translation_bridge COMMAND alnativeimtranslation_test)
    set_tests_properties(newview/native_im_translation_bridge PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 45)
    add_test(NAME newview/native_im_translation_live COMMAND alnativeimtranslation_test --live)
    set_tests_properties(newview/native_im_translation_live PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 45)
  endif()
  set_source_files_properties(tests/alnativeframeplan_completion_test.mm
    PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
  set(
    test_libs
    llfilesystem
    llmath
    llcommon
    llmessage
    llcorehttp
    llplugin
    llappearance
    llprimitive
    lllogin
    alrender
  )
  set(test_project ${AL_VIEWER_BINARY_NAME})
  get_property(newview_includes TARGET ${test_project} PROPERTY INTERFACE_INCLUDE_DIRECTORIES)

  # What the tests take of the rest of the viewer, faked once. Objects, which
  # a test links whole, since what reaches for them is a library the linker
  # may read after an archive of them; a test names them where it needs them.
  add_library(newview_test_fakes OBJECT tests/newview_test_fakes.cpp)
  # The harness for its headers: the recovery writer's helper names the state
  # guard and the teardown.
  target_link_libraries(newview_test_fakes PRIVATE al::flags al_test_support llcommon)
  set_target_properties(newview_test_fakes PROPERTIES FOLDER "Tests/${test_project}")
  # The viewer's settings group, gSavedSettings, for a test whose code reads
  # it: a group made as the process starts, so linked by those tests alone.
  add_library(newview_test_settings OBJECT tests/newview_test_settings.cpp)
  target_link_libraries(newview_test_settings PRIVATE al::flags llxml)
  set_target_properties(newview_test_settings PROPERTIES FOLDER "Tests/${test_project}")
  # What Script Studio's units call of the rest of the viewer, which no test
  # builds: one stand-in each.
  add_library(newview_studio_test_stubs OBJECT tests/alscriptstudio_stubs.cpp)
  target_include_directories(
    newview_studio_test_stubs
    PRIVATE ${newview_includes} ${INDRA_SOURCE_DIR}/test ${INDRA_SOURCE_DIR}/llmath
  )
  target_link_libraries(newview_studio_test_stubs PRIVATE al::flags llui alscript ${test_libs})
  set_target_properties(newview_studio_test_stubs PROPERTIES FOLDER "Tests/${test_project}")
  # The object cache as its test has it: with LL_TEST, which leaves out what
  # reads the viewer's settings and the cull. On this object alone, since
  # the viewer compiles the same file without it.
  add_library(newview_test_llvocache OBJECT llvocache.cpp)
  target_include_directories(
    newview_test_llvocache
    PRIVATE ${newview_includes} ${INDRA_SOURCE_DIR}/llmath
  )
  target_compile_definitions(newview_test_llvocache PRIVATE "LL_TEST=llvocache" "LL_TEST_llvocache")
  target_link_libraries(newview_test_llvocache PRIVATE al::flags llui ${test_libs})
  set_target_properties(newview_test_llvocache PROPERTIES FOLDER "Tests/${test_project}")
  # What the viewer's tests share a process with, made before the first case
  # and watched after each: the queue standing in for the main loop's, the
  # recovery writer's thread, the settings groups, Script Studio's recovery,
  # history and viewer, and llcommon's checks but for its event pumps made
  # afresh for each case, which the viewer's own event APIs listen on from
  # before main. llui's and llrender's checks make the UI and watch it.
  add_library(newview_test_checks OBJECT tests/newview_test_checks.cpp)
  target_include_directories(
    newview_test_checks
    PRIVATE ${newview_includes} ${INDRA_SOURCE_DIR}/llmath
  )
  target_link_libraries(
    newview_test_checks
    PRIVATE al::flags al_test_support llui alscript ${test_libs}
  )
  set_target_properties(newview_test_checks PROPERTIES FOLDER "Tests/${test_project}")
  # A viewer texture's boost level, which the world map's tests reach.
  add_library(newview_test_viewertexture OBJECT tests/llviewertexture_stub.cpp)
  target_include_directories(
    newview_test_viewertexture
    PRIVATE ${newview_includes} ${INDRA_SOURCE_DIR}/llmath
  )
  target_link_libraries(newview_test_viewertexture PRIVATE al::flags llui ${test_libs})
  set_target_properties(newview_test_viewertexture PROPERTIES FOLDER "Tests/${test_project}")

  # The viewer's own code, in one binary, each test file run in a process of
  # its own. There is no library of the viewer to link, so each file of it a
  # test needs is compiled here, once. The UI is up before the first case,
  # as llui's tests have it, from the source tree's skins and fonts.
  al_add_test_binary(
    newview_tests
    PROJECT ${test_project}
    SOURCES
      tests/alnativeimtranslationhandle_test.cpp
      tests/alprobeupdateadmission_test.cpp
      tests/alnativeframeplan_test.cpp
      tests/alnativeframeplan_completion_test.mm
      tests/alavatarpose_test.cpp
      tests/alagentlocationformat_test.cpp
      tests/alapplinks_test.cpp
      tests/albakeproxies_test.cpp
      tests/altextureboost_test.cpp
      tests/alchattimestamp_test.cpp
      tests/alcolorwheelmodel_test.cpp
      tests/alcrashreporter_test.cpp
      tests/alcurvemodel_test.cpp
      tests/aldaycyclelandmarks_test.cpp
      tests/alfeedback_test.cpp
      tests/alfeedbackoutbox_test.cpp
      tests/allens_policy_test.cpp
      tests/alreflection_policy_test.cpp
      tests/alfinalize_policy_test.cpp
      tests/algltfmaterialretry_test.cpp
      tests/algradehistory_test.cpp
      tests/almetalbenchmark_test.cpp
      tests/almetalbenchmark_provenance_test.cpp
      tests/alprobereadiness_test.cpp
      tests/alheropublicationinputs_test.cpp
      tests/lighting_retry_counters_test.cpp
      tests/alpickactionpolicy_test.cpp
      tests/almotionpredictor_test.cpp
      tests/almaturitypreference_test.cpp
      tests/alteleportprogress_test.cpp
      tests/alnotecardembedded_test.cpp
      tests/alrecoverykeeper_test.cpp
      tests/alsceneexplorerpredicate_test.cpp
      tests/alscopedata_test.cpp
      tests/alskinningpalette_test.cpp
      tests/alscriptanalysislane_test.cpp
      tests/alscriptanalyzers_test.cpp
      tests/alscriptcontentsindex_test.cpp
      tests/alscriptcrumbsbar_test.cpp
      tests/alscriptexplorermodel_test.cpp
      tests/alscriptexplorertree_test.cpp
      tests/alscriptexternaleditor_test.cpp
      tests/alscriptinspectorpane_test.cpp
      tests/alscriptitemdrop_test.cpp
      tests/alscriptjobqueue_test.cpp
      tests/alscriptkeymap_test.cpp
      tests/alscriptlookup_test.cpp
      tests/alscriptnavigation_test.cpp
      tests/alscriptobjectcheck_test.cpp
      tests/alscriptoutlinepane_test.cpp
      tests/alscriptoutputpane_test.cpp
      tests/alscriptproblemspane_test.cpp
      tests/alscriptrecompile_test.cpp
      tests/alscriptreferencespane_test.cpp
      tests/alscriptregionusage_test.cpp
      tests/alscriptsaveflow_test.cpp
      tests/alscriptsearchpane_test.cpp
      tests/alscriptsnippets_test.cpp
      tests/alscriptstudioaccount_test.cpp
      tests/alscriptstudiocaret_test.cpp
      tests/alscriptstudiochecking_test.cpp
      tests/alscriptstudiocommands_test.cpp
      tests/alscriptstudiocomparepairs_test.cpp
      tests/alscriptstudiocomparewith_test.cpp
      tests/alscriptstudiodoc_test.cpp
      tests/alscriptstudioexpandedcompare_test.cpp
      tests/alscriptstudiofiles_test.cpp
      tests/alscriptstudiohistory_test.cpp
      tests/alscriptstudiomasters_test.cpp
      tests/alscriptstudiomerging_test.cpp
      tests/alscriptstudioorphans_test.cpp
      tests/alscriptstudiorecovery_test.cpp
      tests/alscriptstudiosaving_test.cpp
      tests/alscriptstudioselections_test.cpp
      tests/alscriptstudiovim_test.cpp
      tests/alscriptstudioweighing_test.cpp
      tests/alscriptstudiowords_test.cpp
      tests/alscripttheme_test.cpp
      tests/alscripttypes_test.cpp
      tests/alscriptweightspane_test.cpp
      tests/alterrainsurfacemaps_test.cpp
      tests/altexturememoryaccounting_test.cpp
      tests/altexturepressurequeue_test.cpp
      tests/altexturetable_test.cpp
      tests/alwhitebalancesolver_test.cpp
      tests/cppfeatures_test.cpp
      tests/llagentaccess_test.cpp
      tests/llautoreplace_test.cpp
      tests/llhttpretrypolicy_test.cpp
      tests/llversioninfo_test.cpp
      tests/llviewerassetstats_test.cpp
      tests/llviewercontrollistener_test.cpp
      tests/llvocache_test.cpp
      tests/alimpostorangle_test.cpp
      tests/llvoavatar_attachment_visibility_test.cpp
      tests/lutcube_test.cpp
      tests/noise_test.cpp
    UNIT
      alnativeframeplan.cpp
      alagentlocationformat.cpp
      alapplinks.cpp
      albakeproxies.cpp
      alchattimestamp.cpp
      alcolorwheelmodel.cpp
      alcrashreporter.cpp
      alcurvemodel.cpp
      aldaycyclelandmarks.cpp
      alfeedback.cpp
      alfeedbackoutbox.cpp
      algradehistory.cpp
      almetalbenchmark.cpp
      alprobereadiness.cpp
      almotionpredictor.cpp
      alnotecardembedded.cpp
      alrecovery.cpp
      alrecoverykeeper.cpp
      alsceneexplorerpredicate.cpp
      alscopedata.cpp
      alscriptanalysislane.cpp
      alscriptanalyzers.cpp
      alscriptcontentsindex.cpp
      alscriptcrumbsbar.cpp
      alscriptexplorermodel.cpp
      alscriptexplorertree.cpp
      alscriptexternaleditor.cpp
      alscriptinspectorpane.cpp
      alscriptitemdrop.cpp
      alscriptkeymap.cpp
      alscriptkeypresets.cpp
      alscriptlookup.cpp
      alscriptnavigation.cpp
      alscriptnoticebar.cpp
      alscriptobjectcheck.cpp
      alscriptoutlinepane.cpp
      alscriptoutputpane.cpp
      alscriptproblemspane.cpp
      alscriptrecompile.cpp
      alscriptreferencespane.cpp
      alscriptregionusage.cpp
      alscriptsaveflow.cpp
      alscriptsearch.cpp
      alscriptsearchpane.cpp
      alscriptsnippets.cpp
      alscriptstudioaccount.cpp
      alscriptstudiocaret.cpp
      alscriptstudiochecking.cpp
      alscriptstudiocommands.cpp
      alscriptstudiocomparepairs.cpp
      alscriptstudiocomparewith.cpp
      alscriptstudiodoc.cpp
      alscriptstudioexpandedcompare.cpp
      alscriptstudiofileio.cpp
      alscriptstudiofiles.cpp
      alscriptstudiohistory.cpp
      alscriptstudiomasters.cpp
      alscriptstudiomerging.cpp
      alscriptstudioorphans.cpp
      alscriptstudioplaces.cpp
      alscriptstudiorecovery.cpp
      alscriptstudiosaving.cpp
      alscriptstudioselections.cpp
      alscriptstudioviewer.cpp
      alscriptstudiovim.cpp
      alscriptstudioweighing.cpp
      alscriptstudiowords.cpp
      alscripttheme.cpp
      alscripttypes.cpp
      alscriptweightspane.cpp
      alwhitebalancesolver.cpp
      llagentaccess.cpp
      llautoreplace.cpp
      llhttpretrypolicy.cpp
      llversioninfo.cpp
      llviewerassetstats.cpp
      llviewercontrollistener.cpp
      lutcube.cpp
      noise.cpp
    LIBRARIES almetal llui alscript ll::slua llxml ${test_libs}
    SUPPORT
      newview_test_fakes
      newview_test_settings
      newview_studio_test_stubs
      newview_test_llvocache
      newview_test_checks
      llui_test_checks
      llrender_test_checks
    DEFINES
      "LLUI_TEST_APP_DIR=\"${INDRA_SOURCE_DIR}/newview\""
      "AL_LSL_DEFINITIONS_DIR=\"${LSL_DEFINITIONS_DIR}\""
  )

  # Linden's tests that stand in for parts of the viewer, llui and llxml by
  # hand, each in its own way, so that no two could share a binary: a
  # binary each, until one set of fakes replaces their stubs. Most take
  # llui's headers, which the viewer's precompiled header names, without its
  # library, whose code they stub.
  set(llui_headers $<TARGET_PROPERTY:llui,INTERFACE_INCLUDE_DIRECTORIES>)
  al_add_test_binary(
    alquietdiagnostics_controller_test
    PROJECT ${test_project}
    SOURCES tests/alquietdiagnostics_controller_test.mm
    UNIT alquietdiagnostics.cpp llversioninfo.cpp
    LIBRARIES almetal ${test_libs}
    INCLUDES ${llui_headers}
  )
  set_source_files_properties(tests/alquietdiagnostics_controller_test.mm
      PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
  al_add_test_binary(
    lldateutil_test
    PROJECT ${test_project}
    SOURCES tests/lldateutil_test.cpp
    UNIT lldateutil.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    lllogininstance_test
    PROJECT ${test_project}
    SOURCES tests/lllogininstance_test.cpp
    UNIT lllogininstance.cpp llversioninfo.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  # A parcel's information handed to its observers and to the URL entries
  # that name it: llui's own, rather than stubs of them.
  al_add_test_binary(
    llremoteparcelrequest_test
    PROJECT ${test_project}
    SOURCES tests/llremoteparcelrequest_test.cpp
    UNIT llremoteparcelrequest.cpp
    LIBRARIES llui ${test_libs}
    SUPPORT newview_test_fakes
  )
  al_add_test_binary(
    llsecapi_test
    PROJECT ${test_project}
    SOURCES tests/llsecapi_test.cpp
    UNIT llsecapi.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    llsechandler_basic_test
    PROJECT ${test_project}
    SOURCES tests/llsechandler_basic_test.cpp
    UNIT llsechandler_basic.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    newview_gltf_primitive_tests
    PROJECT ${test_project}
    SOURCES tests/gltf_primitive_test.cpp
    UNIT gltf/primitive.cpp
    LIBRARIES llui ${test_libs}
    INCLUDES ${llui_headers} ${CMAKE_CURRENT_SOURCE_DIR}/gltf
  )
  al_add_test_binary(
    alsculptcopy_test
    PROJECT ${test_project}
    SOURCES tests/alsculptcopy_test.cpp
    LIBRARIES llimage llmath llcommon
  )
  al_add_test_binary(
    llslurl_test
    PROJECT ${test_project}
    SOURCES tests/llslurl_test.cpp
    UNIT llslurl.cpp llviewernetwork.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  if(Python3_Interpreter_FOUND)
    set(media_zoom_source "${CMAKE_CURRENT_BINARY_DIR}/media_zoom_generated.cpp")
    add_custom_command(OUTPUT "${media_zoom_source}"
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/media_zoom_source.py"
        --emit-source "${media_zoom_source}"
      DEPENDS llviewermedia.cpp tests/media_zoom_source.py tests/media_zoom_fixture.cpp
      VERBATIM)
    add_executable(almedia_zoom_tests "${media_zoom_source}")
    target_link_libraries(almedia_zoom_tests PRIVATE al::flags)
    add_test(NAME newview/media_zoom COMMAND almedia_zoom_tests)
    set_tests_properties(newview/media_zoom PROPERTIES TIMEOUT 10 LABELS "alchemy-bin")

    set(url_trust_source "${CMAKE_CURRENT_BINARY_DIR}/url_notification_trust_generated.cpp")
    add_custom_command(OUTPUT "${url_trust_source}"
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/url_notification_trust_test.py"
        --emit-source "${url_trust_source}"
      DEPENDS llweb.cpp llagenthandler.cpp llcommandhandler.cpp lltoastpanel.cpp lltoastnotifypanel.cpp
        lltoastscripttextbox.cpp tests/url_notification_trust_test.py tests/url_notification_trust_fixture.cpp
      VERBATIM)
    add_executable(url_notification_trust_contract_test "${url_trust_source}")
    target_link_libraries(url_notification_trust_contract_test PRIVATE al::flags llcommon)
    add_test(NAME newview/url_notification_trust_contract COMMAND url_notification_trust_contract_test)
    set_tests_properties(newview/url_notification_trust_contract PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
  endif()
  al_add_test_binary(
    lltextureinfo_test
    PROJECT ${test_project}
    SOURCES tests/lltextureinfo_test.cpp
    UNIT lltextureinfo.cpp
    LIBRARIES llxml ${test_libs}
    SUPPORT newview_test_settings
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    llviewerhelputil_test
    PROJECT ${test_project}
    SOURCES tests/llviewerhelputil_test.cpp
    UNIT llviewerhelputil.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    llviewernetwork_test
    PROJECT ${test_project}
    SOURCES tests/llviewernetwork_test.cpp
    UNIT llviewernetwork.cpp
    LIBRARIES ${test_libs}
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    llworldmap_test
    PROJECT ${test_project}
    SOURCES tests/llworldmap_test.cpp
    UNIT llworldmap.cpp
    LIBRARIES ${test_libs}
    SUPPORT newview_test_viewertexture
    INCLUDES ${llui_headers}
  )
  al_add_test_binary(
    llworldmipmap_test
    PROJECT ${test_project}
    SOURCES tests/llworldmipmap_test.cpp
    UNIT llworldmipmap.cpp
    LIBRARIES ${test_libs}
    SUPPORT newview_test_viewertexture
    INCLUDES ${llui_headers}
  )
  if(DARWIN AND Python3_Interpreter_FOUND)
    add_test(NAME "newview/voice_provisioning_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_provisioning_test.py")
    set_tests_properties("newview/voice_provisioning_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/voice_channel_lifetime_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/voice_channel_lifetime_test.py")
    set_tests_properties("newview/voice_channel_lifetime_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/conference_invitation_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/conference_invitation_test.py")
    set_tests_properties("newview/conference_invitation_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(seated_crossing_kill_contract_source "${CMAKE_CURRENT_BINARY_DIR}/seated_crossing_kill_contract_generated.cpp")
    add_custom_command(OUTPUT "${seated_crossing_kill_contract_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/seated_crossing_kill_contract_test.py"
        --emit-source "${seated_crossing_kill_contract_source}"
      DEPENDS llviewermessage.cpp llviewerobject.cpp llviewerobjectlist.cpp llvoavatarself.cpp
        llvocache.h ../llmath/xform.cpp ../llprimitive/alobjectupdate.cpp
        tests/seated_crossing_kill_contract_test.py tests/seated_crossing_kill_contract_fixture.cpp
      VERBATIM)
    add_executable(seated_crossing_kill_contract_test "${seated_crossing_kill_contract_source}")
    target_link_libraries(seated_crossing_kill_contract_test PRIVATE al::flags)
    target_compile_features(seated_crossing_kill_contract_test PRIVATE cxx_std_20)
    target_compile_options(seated_crossing_kill_contract_test PRIVATE
      -Wno-unused-parameter -fsanitize=address,undefined
      -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(seated_crossing_kill_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/seated_crossing_kill_contract" COMMAND seated_crossing_kill_contract_test)
    set_tests_properties("newview/seated_crossing_kill_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(inventory_focus_contract_source "${CMAKE_CURRENT_BINARY_DIR}/inventory_focus_contract_generated.cpp")
    add_custom_command(OUTPUT "${inventory_focus_contract_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/inventory_focus_contract_test.py"
        --emit-source "${inventory_focus_contract_source}"
      DEPENDS llinventorypanel.cpp llinventorypanel.h llinventorybridge.cpp llavataractions.cpp
        tests/inventory_focus_contract_test.py tests/inventory_focus_contract_fixture.cpp
      VERBATIM)
    add_executable(inventory_focus_contract_test "${inventory_focus_contract_source}")
    target_link_libraries(inventory_focus_contract_test PRIVATE al::flags)
    target_compile_features(inventory_focus_contract_test PRIVATE cxx_std_20)
    target_compile_options(inventory_focus_contract_test PRIVATE
      -Wno-unused-parameter -fsanitize=address,undefined
      -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(inventory_focus_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/inventory_focus_contract" COMMAND inventory_focus_contract_test)
    set_tests_properties("newview/inventory_focus_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    find_package(Threads REQUIRED)
    set(tinygltf_helper_source "${CMAKE_CURRENT_BINARY_DIR}/tinygltf_helper_generated.cpp")
    add_custom_command(OUTPUT "${tinygltf_helper_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/tinygltf_helper_source.py"
        --emit-source "${tinygltf_helper_source}"
      DEPENDS lltinygltfhelper.cpp tests/tinygltf_helper_source.py
      VERBATIM)
    al_add_test_binary(
      lltinygltfhelper_tests
      PROJECT ${test_project}
      SOURCES tests/lltinygltfhelper_test.cpp
      UNIT "${tinygltf_helper_source}"
      LIBRARIES llcommon ll::tinygltf
    )

    # Compile the regional material owner's current methods with controlled
    # app/world boundaries; real coroutines, materials, signals and zip remain.
    set(regional_material_source "${CMAKE_CURRENT_BINARY_DIR}/llmaterialmgr_test.cpp")
    add_custom_command(OUTPUT "${regional_material_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/llmaterialmgr_source.py"
        --emit-source "${regional_material_source}"
      DEPENDS llmaterialmgr.cpp llmaterialmgr.h
        tests/llmaterialmgr_source.py tests/llmaterialmgr_fixture.cpp
      VERBATIM)
    al_add_test_binary(alregional_material_tests
      PROJECT ${test_project}
      SOURCES "${regional_material_source}"
      LIBRARIES llprimitive)
    target_compile_options(alregional_material_tests PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(alregional_material_tests PRIVATE -fsanitize=address,undefined)

    set(texture_scheduling_source "${CMAKE_CURRENT_BINARY_DIR}/texture_scheduling_generated.cpp")
    add_custom_command(OUTPUT "${texture_scheduling_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/texture_scheduling_contract_test.py"
        --emit-source "${texture_scheduling_source}"
      DEPENDS lltexturecache.cpp lltexturefetch.cpp llviewertexturelist.cpp
        tests/texture_scheduling_contract_test.py tests/texture_scheduling_fixture.cpp
      VERBATIM)
    add_executable(altexture_scheduling_tests "${texture_scheduling_source}")
    target_link_libraries(altexture_scheduling_tests PRIVATE al::flags)
    add_test(NAME newview/texture_scheduling COMMAND altexture_scheduling_tests)
    set_tests_properties(newview/texture_scheduling PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    set(asset_admission_source "${CMAKE_CURRENT_BINARY_DIR}/asset_admission_generated.cpp")
    add_custom_command(OUTPUT "${asset_admission_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/asset_admission_contract_test.py"
        --emit-source "${asset_admission_source}"
      DEPENDS lltexturecache.cpp lltexturefetch.cpp ../llaudio/llaudiodecodemgr.cpp
        tests/asset_admission_contract_test.py tests/asset_admission_fixture.cpp
      VERBATIM)
    add_executable(alasset_admission_tests "${asset_admission_source}")
    target_link_libraries(alasset_admission_tests PRIVATE al::flags)
    target_compile_options(alasset_admission_tests PRIVATE -Wno-unused-parameter)
    add_test(NAME newview/asset_admission COMMAND alasset_admission_tests)
    set_tests_properties(newview/asset_admission PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    add_executable(toolbar_autohide_clock_test tests/altoolbarautohideclock_test.cpp)
    target_link_libraries(toolbar_autohide_clock_test PRIVATE al::flags)
    add_test(NAME newview/toolbar_autohide_clock COMMAND toolbar_autohide_clock_test)
    set_tests_properties(newview/toolbar_autohide_clock PROPERTIES TIMEOUT 10 LABELS "alchemy-bin")

    set(mesh_input_validation_source "${CMAKE_CURRENT_BINARY_DIR}/mesh_input_validation_generated.cpp")
    add_custom_command(OUTPUT "${mesh_input_validation_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/mesh_input_validation_source.py"
        --emit-source "${mesh_input_validation_source}"
      DEPENDS llmeshrepository.cpp llmeshrepository.h
        tests/mesh_input_validation_source.py tests/mesh_input_validation_fixture.cpp
      VERBATIM)
    add_executable(almesh_input_validation_tests "${mesh_input_validation_source}")
    target_link_libraries(almesh_input_validation_tests PRIVATE al::flags llcommon)
    target_compile_options(almesh_input_validation_tests PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(almesh_input_validation_tests PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/mesh_input_validation COMMAND almesh_input_validation_tests)
    set_tests_properties(newview/mesh_input_validation PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    set(gltf_material_fetch_source "${CMAKE_CURRENT_BINARY_DIR}/gltf_material_fetch_generated.cpp")
    add_custom_command(OUTPUT "${gltf_material_fetch_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/algltfmaterialfetch_test.py"
        --emit-source "${gltf_material_fetch_source}"
      DEPENDS algltfmaterialretry.h llfetchedgltfmaterial.cpp llfetchedgltfmaterial.h
        llgltfmateriallist.cpp llgltfmateriallist.h tests/algltfmaterialfetch_test.py
        tests/algltfmaterialfetch_fixture.cpp
      VERBATIM)
    add_executable(algltfmaterialfetch_test "${gltf_material_fetch_source}")
    target_include_directories(algltfmaterialfetch_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(algltfmaterialfetch_test PRIVATE al::flags llprimitive)
    add_test(NAME newview/gltf_material_fetch COMMAND algltfmaterialfetch_test)
    set_tests_properties(newview/gltf_material_fetch PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    file(GLOB native_graphics_localized_resources CONFIGURE_DEPENDS
      "skins/default/xui/*/floater_preferences_graphics_advanced.xml"
      "skins/default/xui/*/settings_comments.xml")
    set(native_graphics_preferences_source "${CMAKE_CURRENT_BINARY_DIR}/native_graphics_preferences_generated.cpp")
    add_custom_command(OUTPUT "${native_graphics_preferences_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/native_graphics_preferences_test.py"
        --emit-source "${native_graphics_preferences_source}"
      DEPENDS llfeaturemanager.cpp llfeaturemanager.h llappviewer.cpp app_settings/cmd_line.xml
        almainresolutionstatus.h
        llfloaterpreferencesgraphicsadvanced.cpp llfloaterpreferencesgraphicsadvanced.h pipeline.cpp pipeline.h llfloaterpreference.cpp
        llfloaterperformance.cpp llpresetsmanager.cpp app_settings/settings.xml
        app_settings/settings_alchemy.xml featuretable.txt featuretable_mac.txt featuretable_linux.txt
        skins/default/xui/en/panel_preferences_graphics1.xml
        skins/default/xui/en/panel_performance_preferences.xml
        skins/default/xui/en/floater_preferences_graphics_advanced.xml
        skins/default/xui/en/panel_lightbox_lens.xml
        skins/default/xui/en/panel_lightbox_scene.xml
        skins/default/xui/en/menu_viewer.xml
        skins/default/xui/en/strings.xml
        ${native_graphics_localized_resources}
        tests/native_graphics_preferences_test.py tests/native_graphics_preferences_fixture.cpp
      VERBATIM)
    add_executable(alnative_graphics_preferences_tests "${native_graphics_preferences_source}")
    target_link_libraries(alnative_graphics_preferences_tests PRIVATE al::flags llcommon)
    target_include_directories(alnative_graphics_preferences_tests PRIVATE "${CMAKE_SOURCE_DIR}/alrender")
    add_test(NAME newview/native_graphics_preferences COMMAND alnative_graphics_preferences_tests)
    set_tests_properties(newview/native_graphics_preferences PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(reconstruction_eligibility_source "${CMAKE_CURRENT_BINARY_DIR}/reconstruction_eligibility_generated.cpp")
    add_custom_command(OUTPUT "${reconstruction_eligibility_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/reconstruction_eligibility_test.py"
        --source-root "${CMAKE_CURRENT_SOURCE_DIR}/../.."
        --emit-source "${reconstruction_eligibility_source}"
      DEPENDS pipeline.cpp pipeline_temporal_reconstruction_native.inl pipeline_temporal_state_native.inl
        almainresolutionstatus.h ../alrender/alrenderresourceinputs.h
        tests/reconstruction_eligibility_test.py tests/reconstruction_eligibility_fixture.cpp
      VERBATIM)
    add_executable(reconstruction_eligibility_test "${reconstruction_eligibility_source}")
    target_link_libraries(reconstruction_eligibility_test PRIVATE al::flags llcommon)
    target_include_directories(reconstruction_eligibility_test PRIVATE "${CMAKE_SOURCE_DIR}/alrender" "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(reconstruction_eligibility_test PRIVATE cxx_std_20)
    target_compile_options(reconstruction_eligibility_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(reconstruction_eligibility_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/reconstruction_eligibility COMMAND reconstruction_eligibility_test)
    set_tests_properties(newview/reconstruction_eligibility PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(interpolation_admission_dir "${CMAKE_CURRENT_BINARY_DIR}/interpolation_admission")
    set(interpolation_admission_source "${interpolation_admission_dir}/actual.cpp")
    add_custom_command(OUTPUT "${interpolation_admission_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/interpolation_admission_test.py"
        --output-dir "${interpolation_admission_dir}"
        --emit-source "${interpolation_admission_source}"
      DEPENDS pipeline.cpp pipeline_temporal_state_native.inl llappviewer.cpp llviewerdisplay.cpp
        ../llrender/llrender.cpp almainresolutionstatus.h ../alrender/alrenderresourceinputs.h
        ../llcommon/stdtypes.h tests/interpolation_admission_test.py tests/interpolation_admission_fixture.cpp
      BYPRODUCTS "${interpolation_admission_dir}/include/almainresolutionstatus.h"
        "${interpolation_admission_dir}/include/alrenderresourceinputs.h"
        "${interpolation_admission_dir}/include/stdtypes.h"
      VERBATIM)
    add_executable(interpolation_admission_test "${interpolation_admission_source}")
    target_link_libraries(interpolation_admission_test PRIVATE al::flags llcommon)
    target_include_directories(interpolation_admission_test PRIVATE "${interpolation_admission_dir}/include")
    target_compile_features(interpolation_admission_test PRIVATE cxx_std_20)
    target_compile_options(interpolation_admission_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(interpolation_admission_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/interpolation_admission COMMAND interpolation_admission_test)
    set_tests_properties(newview/interpolation_admission PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(graphics_preset_roundtrip_source "${CMAKE_CURRENT_BINARY_DIR}/graphics_preset_roundtrip_generated.cpp")
    add_custom_command(OUTPUT "${graphics_preset_roundtrip_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/graphics_preset_roundtrip_test.py"
        --emit-source "${graphics_preset_roundtrip_source}"
      DEPENDS llpresetsmanager.cpp llpresetsmanager.h llagentcamera.h llfloaterpreference.cpp
        app_settings/settings.xml skins/default/xui/en/floater_preferences_graphics_advanced.xml
        tests/graphics_preset_roundtrip_test.py
        tests/graphics_preset_roundtrip_fixture.cpp
      VERBATIM)
    add_executable(algraphics_preset_roundtrip_tests "${graphics_preset_roundtrip_source}")
    target_link_libraries(algraphics_preset_roundtrip_tests PRIVATE al::flags llxml)
    add_test(NAME newview/graphics_preset_roundtrip COMMAND algraphics_preset_roundtrip_tests)
    set_tests_properties(newview/graphics_preset_roundtrip PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    foreach(contract_target altexture_scheduling_tests alnative_graphics_preferences_tests alasset_admission_tests algraphics_preset_roundtrip_tests algltfmaterialfetch_test)
      target_compile_options(${contract_target} PRIVATE
        -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
      target_link_options(${contract_target} PRIVATE -fsanitize=address,undefined)
    endforeach()

    # Exercise the real send body while capturing network and local-echo
    # boundaries, so the original wording can never leak into IM packets.
    set(native_im_echo_source "${CMAKE_CURRENT_BINARY_DIR}/native_im_echo_generated.cpp")
    add_custom_command(OUTPUT "${native_im_echo_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/alnativeimtranslationecho_test.py"
        --emit-source "${native_im_echo_source}"
      DEPENDS llimview.cpp alnativeimtranslationpolicy.h ../llmessage/lldbstrings.h
        tests/alnativeimtranslationecho_test.py tests/alnativeimtranslationecho_test.cpp
      VERBATIM)
    add_executable(alnativeimtranslationecho_test "${native_im_echo_source}")
    target_link_libraries(alnativeimtranslationecho_test PRIVATE al::flags)
    target_compile_features(alnativeimtranslationecho_test PRIVATE cxx_std_23)
    target_include_directories(alnativeimtranslationecho_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(alnativeimtranslationecho_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(alnativeimtranslationecho_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/native_im_translation_echo COMMAND alnativeimtranslationecho_test)
    set_tests_properties(newview/native_im_translation_echo PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    # Exercise production session/promotion methods with controlled asynchronous
    # translation replies; no real messages or model downloads are performed.
    set(native_im_session_source "${CMAKE_CURRENT_BINARY_DIR}/native_im_session_generated.cpp")
    add_custom_command(OUTPUT "${native_im_session_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/alnativeimtranslationsession_test.py"
        --emit-source "${native_im_session_source}"
      DEPENDS llfloaterimsession.cpp llimview.cpp alnativeimtranslationpolicy.h
        tests/alnativeimtranslationsession_test.py tests/alnativeimtranslationsession_test.cpp
      VERBATIM)
    add_executable(alnativeimtranslationsession_test "${native_im_session_source}")
    target_link_libraries(alnativeimtranslationsession_test PRIVATE al::flags)
    target_compile_features(alnativeimtranslationsession_test PRIVATE cxx_std_23)
    target_include_directories(alnativeimtranslationsession_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(alnativeimtranslationsession_test PRIVATE
      -Wno-unused-parameter -fsanitize=address,undefined
      -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(alnativeimtranslationsession_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/native_im_translation_session COMMAND alnativeimtranslationsession_test)
    set_tests_properties(newview/native_im_translation_session PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    # Generate only the current producer/completion bodies; the normal target
    # supplies real LLFile and dependencies for Ninja and Xcode alike.
    set(cache_write_contract_source "${CMAKE_CURRENT_BINARY_DIR}/lltexturecache_write_contract_generated.cpp")
    add_custom_command(OUTPUT "${cache_write_contract_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/lltexturecache_write_test.py"
        --emit-source "${cache_write_contract_source}"
      DEPENDS lltexturecache.cpp
        tests/lltexturecache_write_test.py tests/lltexturecache_write_fixture.cpp
      VERBATIM)
    add_executable(lltexturecache_write_contract_test "${cache_write_contract_source}")
    target_link_libraries(lltexturecache_write_contract_test PRIVATE al::flags llcommon)
    target_compile_options(lltexturecache_write_contract_test PRIVATE
      -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(lltexturecache_write_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/texture_cache_write_contract"
      COMMAND lltexturecache_write_contract_test all)
    set_tests_properties("newview/texture_cache_write_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    # Execute the current restoration body between real child-process I/O and
    # exit handling; keep the crash-reporter bypass covered independently.
    set(signal_handler_ownership_source "${CMAKE_CURRENT_BINARY_DIR}/signal_handler_ownership_generated.cpp")
    add_custom_command(OUTPUT "${signal_handler_ownership_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/signal_handler_ownership_test.py"
        --emit-source "${signal_handler_ownership_source}"
      DEPENDS llappviewersdl.cpp tests/signal_handler_ownership_test.py
        tests/signal_handler_ownership_fixture.cpp
      VERBATIM)
    foreach(signal_variant IN ITEMS normal sentry)
      set(signal_target "alsignal_handler_ownership_${signal_variant}_test")
      add_executable(${signal_target} "${signal_handler_ownership_source}")
      target_link_libraries(${signal_target} PRIVATE al::flags llcommon)
      target_compile_features(${signal_target} PRIVATE cxx_std_20)
      target_compile_options(${signal_target} PRIVATE
        -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
      target_link_options(${signal_target} PRIVATE -fsanitize=address,undefined)
      if(signal_variant STREQUAL "sentry")
        target_compile_definitions(${signal_target} PRIVATE AL_SENTRY=1)
        set(signal_test "newview/signal_handler_ownership_sentry")
      else()
        set(signal_test "newview/signal_handler_ownership")
      endif()
      add_test(NAME "${signal_test}" COMMAND ${signal_target})
      set_tests_properties("${signal_test}" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
    # Execute current UI/consumer bodies using normal generator-independent targets.
    set(startup_image_contract_source "${CMAKE_CURRENT_BINARY_DIR}/startup_image_contract_generated.cpp")
    add_custom_command(OUTPUT "${startup_image_contract_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/llprogressview_start_image_test.py"
        --emit-source "${startup_image_contract_source}"
      DEPENDS llprogressview.cpp tests/llprogressview_start_image_test.py tests/llprogressview_start_image_fixture.cpp
      VERBATIM)
    add_executable(startup_image_contract_test "${startup_image_contract_source}")
    target_link_libraries(startup_image_contract_test PRIVATE al::flags)
    target_compile_features(startup_image_contract_test PRIVATE cxx_std_20)
    target_include_directories(startup_image_contract_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(startup_image_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(startup_image_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/startup_image_contract" COMMAND startup_image_contract_test)
    set_tests_properties("newview/startup_image_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(native_texture_worker_startup_source "${CMAKE_CURRENT_BINARY_DIR}/native_texture_worker_startup_generated.cpp")
    add_custom_command(OUTPUT "${native_texture_worker_startup_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/native_texture_worker_startup_test.py"
        --emit-source "${native_texture_worker_startup_source}"
      DEPENDS llviewerwindow.cpp ../llrender/llimagegl.cpp ../llcommon/threadpool.cpp
        app_settings/settings.xml app_settings/settings_alchemy.xml
        tests/native_texture_worker_startup_test.py tests/native_texture_worker_startup_fixture.cpp
      VERBATIM)
    add_executable(native_texture_worker_startup_test "${native_texture_worker_startup_source}")
    target_link_libraries(native_texture_worker_startup_test PRIVATE al::flags)
    target_compile_features(native_texture_worker_startup_test PRIVATE cxx_std_20)
    target_compile_options(native_texture_worker_startup_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(native_texture_worker_startup_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/native_texture_worker_startup" COMMAND native_texture_worker_startup_test)
    set_tests_properties("newview/native_texture_worker_startup" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(viewer_stats_preference_source "${CMAKE_CURRENT_BINARY_DIR}/viewer_stats_preference_generated.cpp")
    add_custom_command(OUTPUT "${viewer_stats_preference_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/llviewerstats_preference_test.py"
        --emit-source "${viewer_stats_preference_source}"
      DEPENDS llviewerstats.cpp alsafepreferencetelemetry.h ../llxml/llcontrol.cpp
        app_settings/settings.xml app_settings/settings_alchemy.xml
        tests/llviewerstats_preference_test.py tests/llviewerstats_preference_fixture.cpp
      VERBATIM)
    add_executable(viewer_stats_preference_test "${viewer_stats_preference_source}")
    target_link_libraries(viewer_stats_preference_test PRIVATE al::flags llcommon)
    target_compile_features(viewer_stats_preference_test PRIVATE cxx_std_20)
    target_include_directories(viewer_stats_preference_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(viewer_stats_preference_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(viewer_stats_preference_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/viewer_stats_preference_contract" COMMAND viewer_stats_preference_test)
    set_tests_properties("newview/viewer_stats_preference_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(inventory_open_policy_contract_source "${CMAKE_CURRENT_BINARY_DIR}/inventory_open_policy_contract_generated.cpp")
    add_custom_command(OUTPUT "${inventory_open_policy_contract_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/inventory_open_policy_test.py"
        --emit-source "${inventory_open_policy_contract_source}"
      DEPENDS llinventorybridge.cpp tests/inventory_open_policy_test.py tests/inventory_open_policy_fixture.cpp app_settings/settings_alchemy.xml skins/default/xui/en/panel_preferences_interface.xml
      VERBATIM)
    add_executable(inventory_open_policy_contract_test "${inventory_open_policy_contract_source}")
    target_link_libraries(inventory_open_policy_contract_test PRIVATE al::flags)
    target_compile_features(inventory_open_policy_contract_test PRIVATE cxx_std_20)
    target_include_directories(inventory_open_policy_contract_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(inventory_open_policy_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(inventory_open_policy_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/inventory_open_policy_contract" COMMAND inventory_open_policy_contract_test)
    set_tests_properties("newview/inventory_open_policy_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(cinematic_mode_contract_source "${CMAKE_CURRENT_BINARY_DIR}/cinematic_mode_contract_generated.cpp")
    add_custom_command(OUTPUT "${cinematic_mode_contract_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cinematic_mode_contract_test.py"
        --emit-source "${cinematic_mode_contract_source}"
      DEPENDS alcinematicmode.cpp llhudtext.cpp llmoveview.cpp alcinematicmode.h tests/cinematic_mode_contract_test.py tests/cinematic_mode_contract_fixture.cpp app_settings/settings_alchemy.xml skins/default/xui/en/panel_preferences_interface.xml skins/default/xui/en/menu_viewer.xml skins/default/xui/en/notifications.xml
      VERBATIM)
    add_executable(cinematic_mode_contract_test "${cinematic_mode_contract_source}")
    target_link_libraries(cinematic_mode_contract_test PRIVATE al::flags)
    target_compile_features(cinematic_mode_contract_test PRIVATE cxx_std_20)
    target_include_directories(cinematic_mode_contract_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(cinematic_mode_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(cinematic_mode_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/cinematic_mode_contract" COMMAND cinematic_mode_contract_test)
    set_tests_properties("newview/cinematic_mode_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/texture_fetch_results_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/llviewertexture_fetch_results_test.py")
    set_tests_properties("newview/texture_fetch_results_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(selection_node_lifetime_source "${CMAKE_CURRENT_BINARY_DIR}/selection_node_lifetime_generated.cpp")
    add_custom_command(OUTPUT "${selection_node_lifetime_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/selection_node_lifetime_test.py"
        --emit-source "${selection_node_lifetime_source}"
      DEPENDS llselectmgr.cpp tests/selection_node_lifetime_test.py tests/selection_node_lifetime_fixture.cpp
      VERBATIM)
    add_executable(selection_node_lifetime_test "${selection_node_lifetime_source}")
    target_link_libraries(selection_node_lifetime_test PRIVATE al::flags)
    target_compile_features(selection_node_lifetime_test PRIVATE cxx_std_20)
    target_compile_options(selection_node_lifetime_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(selection_node_lifetime_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/selection_node_lifetime" COMMAND selection_node_lifetime_test)
    set_tests_properties("newview/selection_node_lifetime" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(texture_http_route_source "${CMAKE_CURRENT_BINARY_DIR}/texture_http_route_generated.cpp")
    add_custom_command(OUTPUT "${texture_http_route_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/texture_http_route_contract_test.py"
        --emit-source "${texture_http_route_source}"
      DEPENDS lltexturefetch.cpp
        tests/texture_http_route_contract_test.py tests/texture_http_route_fixture.cpp
      VERBATIM)
    add_executable(texture_http_route_contract_test "${texture_http_route_source}")
    target_compile_features(texture_http_route_contract_test PRIVATE cxx_std_20)
    target_link_libraries(texture_http_route_contract_test PRIVATE al::flags)
    target_compile_options(texture_http_route_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(texture_http_route_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/texture_http_route_contract COMMAND texture_http_route_contract_test)
    set_tests_properties(newview/texture_http_route_contract PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    set(viewerasset_region_source "${CMAKE_CURRENT_BINARY_DIR}/viewerasset_region_generated.cpp")
    add_custom_command(OUTPUT "${viewerasset_region_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/viewerasset_region_contract_test.py"
        --emit-source "${viewerasset_region_source}"
      DEPENDS llviewerassetstorage.cpp ../llmessage/llassetstorage.cpp
        tests/viewerasset_region_contract_test.py tests/viewerasset_region_contract_fixture.cpp
      VERBATIM)
    add_executable(viewerasset_region_contract_test "${viewerasset_region_source}")
    target_compile_features(viewerasset_region_contract_test PRIVATE cxx_std_20)
    target_link_libraries(viewerasset_region_contract_test PRIVATE al::flags Boost::headers ll::fmt)
    target_compile_options(viewerasset_region_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(viewerasset_region_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/viewerasset_region_contract COMMAND viewerasset_region_contract_test)
    set_tests_properties(newview/viewerasset_region_contract PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(rigged_appearance_source "${CMAKE_CURRENT_BINARY_DIR}/rigged_appearance_generated.cpp")
    add_custom_command(OUTPUT "${rigged_appearance_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/rigged_appearance_test.py"
        --emit-source "${rigged_appearance_source}"
      DEPENDS llvovolume.cpp alriggedappearance.h
        tests/rigged_appearance_test.py tests/rigged_appearance_fixture.cpp
        tests/seed_capability_grant_contract_test.py
      VERBATIM)
    add_executable(rigged_appearance_test "${rigged_appearance_source}")
    target_compile_features(rigged_appearance_test PRIVATE cxx_std_20)
    target_include_directories(rigged_appearance_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(rigged_appearance_test PRIVATE al::flags)
    target_compile_options(rigged_appearance_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(rigged_appearance_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/rigged_appearance COMMAND rigged_appearance_test)
    set_tests_properties(newview/rigged_appearance PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    set(avatar_attachment_recovery_source "${CMAKE_CURRENT_BINARY_DIR}/avatar_attachment_recovery_generated.cpp")
    add_custom_command(OUTPUT "${avatar_attachment_recovery_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/avatar_attachment_recovery_test.py"
        --emit-source "${avatar_attachment_recovery_source}"
      DEPENDS llvoavatar.cpp llviewerregion.cpp alattachmentrecovery.h
        tests/avatar_attachment_recovery_test.py tests/avatar_attachment_recovery_fixture.cpp
        tests/seed_capability_grant_contract_test.py
      VERBATIM)
    add_executable(avatar_attachment_recovery_test "${avatar_attachment_recovery_source}")
    target_compile_features(avatar_attachment_recovery_test PRIVATE cxx_std_20)
    target_include_directories(avatar_attachment_recovery_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(avatar_attachment_recovery_test PRIVATE al::flags)
    target_compile_options(avatar_attachment_recovery_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(avatar_attachment_recovery_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/avatar_attachment_recovery COMMAND avatar_attachment_recovery_test)
    set_tests_properties(newview/avatar_attachment_recovery PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")

    set(seed_capability_grant_source "${CMAKE_CURRENT_BINARY_DIR}/seed_capability_grant_generated.cpp")
    add_custom_command(OUTPUT "${seed_capability_grant_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/seed_capability_grant_contract_test.py"
        --emit-source "${seed_capability_grant_source}"
      DEPENDS llviewerregion.cpp llviewerregion.h ../llcorehttp/llhttpconstants.cpp
        tests/seed_capability_grant_contract_test.py tests/seed_capability_grant_contract_fixture.cpp
      VERBATIM)
    add_executable(seed_capability_grant_contract_test "${seed_capability_grant_source}")
    target_compile_features(seed_capability_grant_contract_test PRIVATE cxx_std_20)
    target_link_libraries(seed_capability_grant_contract_test PRIVATE al::flags llcommon Boost::headers)
    target_compile_options(seed_capability_grant_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(seed_capability_grant_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME newview/seed_capability_grant_contract COMMAND seed_capability_grant_contract_test)
    set_tests_properties(newview/seed_capability_grant_contract PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/vocache_admission_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/vocache_admission_contract_test.py")
    set_tests_properties("newview/vocache_admission_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/vocache_recovery_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/vocache_recovery_contract_test.py")
    set_tests_properties("newview/vocache_recovery_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/gltf_split_faces"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/algltfsplitfaces_test.py")
    set_tests_properties("newview/gltf_split_faces"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/texture_aux_recovery"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/llviewertexture_aux_recovery_test.py")
    set_tests_properties("newview/texture_aux_recovery"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_test(NAME "newview/avatar_palette_contract"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/avatar_palette_contract_test.py")
    set_tests_properties("newview/avatar_palette_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_executable(alworldretentioninputs_test tests/alworldretentioninputs_test.cpp)
    target_link_libraries(alworldretentioninputs_test PRIVATE al::flags Threads::Threads)
    target_include_directories(alworldretentioninputs_test PRIVATE "${CMAKE_SOURCE_DIR}/llcommon")
    target_compile_features(alworldretentioninputs_test PRIVATE cxx_std_20)
    target_compile_options(alworldretentioninputs_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(alworldretentioninputs_test PRIVATE -fsanitize=address,undefined)
    foreach(mode IN ITEMS disabled enabled classification schema)
      add_test(NAME "newview/world_retention_inputs_${mode}" COMMAND alworldretentioninputs_test "${mode}")
      set_tests_properties("newview/world_retention_inputs_${mode}"
        PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
    set(final_snapshot_source "${CMAKE_CURRENT_BINARY_DIR}/actual_final_snapshot.cpp")
    add_custom_command(OUTPUT "${final_snapshot_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/save_final_snapshot_contract_test.py"
        --emit-source "${final_snapshot_source}"
      DEPENDS tests/save_final_snapshot_contract_test.py tests/save_final_snapshot_fixture.cpp llappviewer.cpp
      VERBATIM)
    add_executable(final_snapshot_contract_test "${final_snapshot_source}")
    target_link_libraries(final_snapshot_contract_test PRIVATE al::flags)
    target_compile_features(final_snapshot_contract_test PRIVATE cxx_std_20)
    target_compile_options(final_snapshot_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(final_snapshot_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/final_snapshot_contract" COMMAND final_snapshot_contract_test)
    set_tests_properties("newview/final_snapshot_contract"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    add_executable(zero_lighting_inputs_test tests/zero_lighting_inputs_test.cpp)
    target_link_libraries(zero_lighting_inputs_test PRIVATE al::flags Threads::Threads)
    target_include_directories(zero_lighting_inputs_test PRIVATE "${CMAKE_SOURCE_DIR}/llcommon")
    target_compile_features(zero_lighting_inputs_test PRIVATE cxx_std_20)
    target_compile_options(zero_lighting_inputs_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(zero_lighting_inputs_test PRIVATE -fsanitize=address,undefined)
    foreach(mode IN ITEMS disabled enabled)
      add_test(NAME "newview/zero_lighting_inputs_${mode}" COMMAND zero_lighting_inputs_test "${mode}")
      set_tests_properties("newview/zero_lighting_inputs_${mode}"
        PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
    add_executable(snapshot_failure_inputs_test tests/snapshot_failure_inputs_test.cpp)
    target_link_libraries(snapshot_failure_inputs_test PRIVATE al::flags ll::fmt)
    target_include_directories(snapshot_failure_inputs_test PRIVATE "${CMAKE_SOURCE_DIR}/llcommon")
    target_compile_features(snapshot_failure_inputs_test PRIVATE cxx_std_20)
    target_compile_options(snapshot_failure_inputs_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(snapshot_failure_inputs_test PRIVATE -fsanitize=address,undefined)
    foreach(mode IN ITEMS disabled enabled)
      add_test(NAME "newview/snapshot_failure_inputs_${mode}" COMMAND snapshot_failure_inputs_test "${mode}")
      set_tests_properties("newview/snapshot_failure_inputs_${mode}"
        PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
    set(cinematic_mouselook_source "${CMAKE_CURRENT_BINARY_DIR}/cinematic_mouselook_contract_generated.cpp")
    add_custom_command(OUTPUT "${cinematic_mouselook_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/cinematic_mouselook_contract_test.py"
        --emit-source "${cinematic_mouselook_source}"
      DEPENDS tests/cinematic_mouselook_contract_test.py tests/cinematic_mouselook_contract_fixture.cpp
        alcinematicmode.cpp alcinematicmode.h llagent.cpp llagentcamera.cpp llviewerwindow.cpp
        ../llui/llfloater.cpp ../llui/llview.h
      VERBATIM)
    add_executable(cinematic_mouselook_contract_test "${cinematic_mouselook_source}")
    target_link_libraries(cinematic_mouselook_contract_test PRIVATE al::flags llcommon)
    target_include_directories(cinematic_mouselook_contract_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(cinematic_mouselook_contract_test PRIVATE cxx_std_20)
    target_compile_options(cinematic_mouselook_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(cinematic_mouselook_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/cinematic_mouselook_contract" COMMAND cinematic_mouselook_contract_test)
    set_tests_properties("newview/cinematic_mouselook_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    # Execute the real bridge visitor, visibility producer and camera consumer.
    # Regenerate whenever either production body changes; do not test a stale copy.
    set(bridge_camera_source "${CMAKE_CURRENT_BINARY_DIR}/bridge_camera_contract_generated.cpp")
    add_custom_command(OUTPUT "${bridge_camera_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/lldrawable_bridge_camera_test.py"
        --source-root "${CMAKE_SOURCE_DIR}/.." --emit-source "${bridge_camera_source}"
      DEPENDS lldrawable.cpp pipeline.cpp tests/lldrawable_bridge_camera_test.py
        tests/lldrawable_bridge_camera_fixture.cpp
      VERBATIM)
    add_executable(bridge_camera_contract_test "${bridge_camera_source}")
    target_link_libraries(bridge_camera_contract_test PRIVATE al::flags)
    target_compile_features(bridge_camera_contract_test PRIVATE cxx_std_20)
    target_compile_options(bridge_camera_contract_test PRIVATE
      -Wno-unused-parameter -fsanitize=address,undefined
      -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(bridge_camera_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/bridge_camera_contract" COMMAND bridge_camera_contract_test)
    set_tests_properties("newview/bridge_camera_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(world_view_scale_source "${CMAKE_CURRENT_BINARY_DIR}/world_view_scale_contract_generated.cpp")
    add_custom_command(OUTPUT "${world_view_scale_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/world_view_scale_contract_test.py"
        --emit-source "${world_view_scale_source}"
      DEPENDS llviewerwindow.cpp tests/world_view_scale_contract_test.py tests/world_view_scale_contract_fixture.cpp
      VERBATIM)
    add_executable(world_view_scale_contract_test "${world_view_scale_source}")
    target_link_libraries(world_view_scale_contract_test PRIVATE al::flags llmath)
    target_include_directories(world_view_scale_contract_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../alrender")
    target_compile_features(world_view_scale_contract_test PRIVATE cxx_std_20)
    target_compile_options(world_view_scale_contract_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(world_view_scale_contract_test PRIVATE -fsanitize=address,undefined)
    add_test(NAME "newview/world_view_scale_contract" COMMAND world_view_scale_contract_test)
    set_tests_properties("newview/world_view_scale_contract" PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    set(hud_texture_inputs_source "${CMAKE_CURRENT_BINARY_DIR}/hud_texture_inputs_generated.cpp")
    add_custom_command(OUTPUT "${hud_texture_inputs_source}"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/hud_texture_inputs_test.py"
        --emit-source "${hud_texture_inputs_source}"
      DEPENDS tests/hud_texture_inputs_test.py tests/hud_texture_inputs_fixture.cpp
        llvovolume.cpp llviewertexture.h llvovolume_hud_texture_inputs.inl alhudtextureinputs.h ../llcommon/alwarningdiagnostics.h
      VERBATIM)
    add_executable(hud_texture_inputs_test "${hud_texture_inputs_source}")
    target_link_libraries(hud_texture_inputs_test PRIVATE al::flags)
    target_include_directories(hud_texture_inputs_test PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/llcommon")
    target_compile_features(hud_texture_inputs_test PRIVATE cxx_std_20)
    target_compile_options(hud_texture_inputs_test PRIVATE
      -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
    target_link_options(hud_texture_inputs_test PRIVATE -fsanitize=address,undefined)
    foreach(mode IN ITEMS disabled enabled exceptions cap)
      add_test(NAME "newview/hud_texture_inputs_${mode}" COMMAND hud_texture_inputs_test "${mode}")
      if(mode STREQUAL "disabled")
        set(hud_diagnostic_optin 0)
      else()
        set(hud_diagnostic_optin 1)
      endif()
      set_tests_properties("newview/hud_texture_inputs_${mode}" PROPERTIES
        ENVIRONMENT "ALCHEMY_WARNING_DIAGNOSTICS=${hud_diagnostic_optin}" TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
    add_library(alwarningdiagnostics_test_peer OBJECT tests/alwarningdiagnostics_test.cpp)
    target_link_libraries(alwarningdiagnostics_test_peer PRIVATE al::flags)
    target_compile_definitions(alwarningdiagnostics_test_peer PRIVATE AL_WARNING_DIAGNOSTICS_SECOND_TU=1)
    add_executable(alwarningdiagnostics_test tests/alwarningdiagnostics_test.cpp
      $<TARGET_OBJECTS:alwarningdiagnostics_test_peer>)
    target_link_libraries(alwarningdiagnostics_test PRIVATE al::flags Threads::Threads)
    foreach(mode IN ITEMS disabled not-one enabled)
      add_test(NAME "newview/warning_diagnostics_${mode}"
        COMMAND alwarningdiagnostics_test "${mode}")
      set_tests_properties("newview/warning_diagnostics_${mode}"
        PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
    add_test(NAME "newview/warning_asset_inputs"
      COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/asset_warning_inputs_test.py")
    set_tests_properties("newview/warning_asset_inputs"
      PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    # Execute the real upload/publication control bodies with failed queue and
    # storage outcomes; these tests need neither a viewer login nor a GPU.
    foreach(thread_check IN ITEMS 0 1)
      add_test(
        NAME "newview/texture_upload_recovery_${thread_check}"
        COMMAND "${Python3_EXECUTABLE}"
          "${CMAKE_CURRENT_SOURCE_DIR}/tests/llviewertexture_upload_recovery_test.py"
          --thread-check "${thread_check}"
      )
      set_tests_properties("newview/texture_upload_recovery_${thread_check}"
        PROPERTIES TIMEOUT 60 LABELS "alchemy-bin")
    endforeach()
  endif()
endif()
