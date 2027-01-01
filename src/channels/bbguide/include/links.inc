// The links of the guide, by the number of the page

#if defined _links_included
	#endinput
#endif
#define _links_included

const LINK_MAX = 54; // 0 is not used
// The items of the first page
const LINK_WHATSNEW = 3;
const LINK_GUIDE = 4;
const LINK_SUPPORT = 44;
const LINK_README = 53;

new g_links[LINK_MAX][64]; // by number, from 1

// The ids of the LINK elements, by number
/* @line 85 */
stock init_links()
{
	g_links[1] = "ln_bnguide";
	g_links[2] = "ln_back";
	g_links[3] = "ln_whatsnew";
	g_links[4] = "ln_guide";
	g_links[5] = "ln_guide_beforeuse";
	g_links[6] = "ln_guide_aboutfee";
	g_links[7] = "ln_guide_aboutcertify";
	g_links[8] = "ln_guide_aboutguide";
	g_links[9] = "ln_guide_whatcan";
	g_links[10] = "ln_guide_whatcan_guide";
	g_links[11] = "ln_guide_whatcan_channel";
	g_links[12] = "ln_guide_whatcan_isp";
	g_links[13] = "ln_guide_whatcan_internet";
	g_links[14] = "ln_guide_whatcan_setting";
	g_links[15] = "ln_guide_operate";
	g_links[19] = "ln_guide_navim";
	g_links[20] = "ln_guide_operationm";
	g_links[16] = "ln_guide_operationm_controler";
	g_links[17] = "ln_guide_operationm_screenkey";
	g_links[18] = "ln_guide_operationm_usbkey";
	g_links[21] = "ln_guide_gamech";
	g_links[22] = "ln_guide_gamech_play";
	g_links[23] = "ln_guide_gamech_end";
	g_links[24] = "ln_guide_gamech_delete";
	g_links[25] = "ln_guide_musicch";
	g_links[26] = "ln_guide_musicch_2";
	g_links[27] = "ln_guide_musicch_record";
	g_links[28] = "ln_guide_musicch_play";
	g_links[29] = "ln_guide_musicch_info";
	g_links[30] = "ln_guide_musicch_edit";
	g_links[31] = "ln_guide_photoch";
	g_links[32] = "ln_guide_photoch_save";
	g_links[33] = "ln_guide_photoch_show";
	g_links[34] = "ln_guide_photoch_info";
	g_links[35] = "ln_guide_photoch_edit";
	g_links[36] = "ln_guide_moviech";
	g_links[37] = "ln_guide_moviech_play";
	g_links[38] = "ln_guide_moviech_info";
	g_links[39] = "ln_guide_setting";
	g_links[40] = "ln_guide_setting_operateinfo";
	g_links[41] = "ln_guide_setting_setting";
	g_links[42] = "ln_guide_setting_netinfo";
	g_links[43] = "ln_guide_setting_datainfo";
	g_links[44] = "ln_support";
	g_links[45] = "ln_support_faq";
	g_links[46] = "ln_support_faq_a";
	g_links[47] = "ln_support_map";
	g_links[48] = "ln_support_map_a";
	g_links[49] = "ln_support_term";
	g_links[50] = "ln_support_term_a";
	g_links[51] = "ln_support_question";
	g_links[52] = "ln_support_question_a";

	g_links[53] = "ln_readme";
}
