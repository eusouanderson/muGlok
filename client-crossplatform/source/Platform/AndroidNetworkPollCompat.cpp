#include "stdafx.h"

#if defined(__ANDROID__)

#include "Platform/AndroidNetworkPollCompat.h"
#include "Platform/WinsockAndroidCompat.h"
#include "WSctlc.h"

#include <android/log.h>
#include <poll.h>

namespace
{
	const char* kLogTag = "mu_android_net";
}

namespace platform
{
	void PollSocketIO(CWsctlc& socket_client)
	{
		SOCKET sock = socket_client.GetSocket();
		if (sock == INVALID_SOCKET)
		{
			return;
		}

		// Drain up to 8 ready TCP chunks per frame to avoid receive backlog
		// during dense monster combat while staying bounded per frame.
		for (int iter = 0; iter < 8; ++iter)
		{
			SOCKET cur_sock = socket_client.GetSocket();
			if (cur_sock == INVALID_SOCKET)
			{
				return;
			}

			struct pollfd pfd = {};
			pfd.fd = cur_sock;
			pfd.events = POLLIN | POLLOUT;

			int result = poll(&pfd, 1, 0);
			if (result <= 0)
			{
				return;
			}

			if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				__android_log_print(ANDROID_LOG_WARN, kLogTag,
					"Socket error event: revents=0x%x", pfd.revents);
				socket_client.Close();
				return;
			}

			if (pfd.revents & POLLOUT)
			{
				socket_client.FDWriteSend();
			}

			if (pfd.revents & POLLIN)
			{
				const int recv_rc = socket_client.nRecv();
				if (recv_rc == 0)
				{
					// Socket closed or would-block with no more bytes ready.
					return;
				}
			}
			else
			{
				return;
			}
		}
	}
}

#endif
