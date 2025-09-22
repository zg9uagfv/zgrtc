//
// Copyright (c) 2019-2025 yanggaofeng
//


#include <yangrtc/YangWhip.h>

#include "YangSrsConnection.h"
#include "YangZlmConnection.h"
#include <yangutil/sys/YangLog.h>
#include <yangutil/sys/YangCUrl.h>
#include <yangutil/sys/YangCString.h>
#include <yangutil/sys/YangHttp.h>

#define Yang_SDP_BUFFERLEN 1024*12

typedef struct{
	void* conn;
	YangPeerInfo peerInfo;
	YangPeerCallback peerCallback;
}YangWhipSession;


/*
主要负责与WHIP服务器进行信令交互以获取远程SDP。以下是该函数的主要作用：
1. **解析URL**：使用`yang_http_url_parse`解析传入的WHIP服务器URL，提取服务器地址、端口和流信息。
2. **发送HTTP POST请求**：使用`yang_http_post`向WHIP服务器发送本地SDP（localSdp），请求建立连接。
3. **处理服务器响应**：
   - 检查HTTP响应状态码是否为"201 Created"，这表示服务器已成功创建WHIP会话。
   - 从响应中提取SDP部分，这是服务器返回的远程SDP。
   - 对SDP进行处理，将"\r\n"替换为"\n"以标准化格式。
4. **输出远程SDP**：如果成功获取远程SDP，则通过`premoteSdp`参数返回给调用者。
5. **错误处理**：如果在任何步骤中出现错误，函数会返回相应的错误代码，并在适当的地方释放已分配的内存。
它通过HTTP POST请求将本地SDP发送到WHIP服务器，并接收服务器的响应SDP，从而完成WebRTC连接的信令交换过程。
*/
static int32_t yang_whip_getSignal(YangMetaConnection *conn,YangPeer* peer,char* url,char** premoteSdp,char* localSdp) {
	int32_t err=Yang_Ok,len;
	YangUrlData urlData={0};

	char *remoteSdp,*p,*p2,*endp,*sdp;

	yang_http_url_parse(peer->peerInfo.familyType,url,&urlData);

	remoteSdp=(char*)yang_calloc(1,Yang_SDP_BUFFERLEN);
	if(yang_http_post(yangtrue,peer->peerInfo.familyType,remoteSdp,urlData.server,
			urlData.port, urlData.stream, (uint8_t*)localSdp, yang_strlen(localSdp))){
		endp=yang_strstr(remoteSdp,"\r\n\r\n");

		if(endp)
			yang_error("\n%s",endp+4);

		err=1;
		yang_error("query whip sdp failure!");
		goto cleanup;
	}

	if(yang_strstr(remoteSdp,"201")&&yang_strstr(remoteSdp,"Created")){
		p2=yang_strstr(remoteSdp,"\r\n\r\n");
		if(p2==NULL){
			err=ERROR_RTC_Whip;
			goto cleanup;
		}


		p=yang_strstr(p2,"v=0");
		if(p){
			len=yang_strlen(p);
			sdp=(char*)yang_calloc(len+1,1);
			yang_cstr_replace(p,sdp, "\r\n", "\n");
			p=yang_strstr(sdp,"\n\n");
			if(p)
				*p=0;

			*premoteSdp=sdp;
			err=Yang_Ok;
		}
	}else{
		err=ERROR_RTC_Whip;
	}
	cleanup:
	yang_free(remoteSdp);
	return err;

}

int32_t yang_whip_connectPeer(YangMetaConnection *conn,YangPeer* peer,char* url){

	int err=Yang_Ok;
	char* remoteSdp=NULL;

	char *localSdp=NULL;
	if((err=conn->createOffer(peer, &localSdp))!=Yang_Ok){
		return yang_error_wrap(err,"create offer fail!");
	}

	if(localSdp) conn->setLocalDescription(peer,localSdp);


	if ((err=yang_whip_getSignal(conn,peer,url,&remoteSdp,localSdp))  == Yang_Ok) {
		if(remoteSdp) conn->setRemoteDescription(peer,remoteSdp);
	}

	yang_free(localSdp);
	yang_free(remoteSdp);
	return err;
}

int32_t yang_whip_connectWhipWhepServer(YangPeer* peer,char* url){
	YangMetaConnection conn={0};
    yang_create_metaConnection(&conn);

	if(peer==NULL)
		return  ERROR_RTC_PEERCONNECTION;


	if(conn.isConnected(peer))
		return Yang_Ok;

	return yang_whip_connectPeer(&conn,peer,url);

}

int32_t yang_whip_connectSfuServer(YangPeer* peer,char* url,int32_t mediaServer){
	YangMetaConnection conn={0};
    yang_create_metaConnection(&conn);

	if(peer==NULL)
		return  ERROR_RTC_PEERCONNECTION;

	if(conn.isConnected(peer))
		return Yang_Ok;


	if(mediaServer==Yang_Server_Zlm)
		return yang_zlm_connectRtcServer(&conn,peer,url);
	if(mediaServer==Yang_Server_Srs)
		return yang_srs_connectRtcServer(&conn,peer,url);

	return ERROR_RTC_PEERCONNECTION;
}

