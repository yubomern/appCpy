import gi
gi.require_version('Gst', '1.0')
gi.require_version('GstRtspServer', '1.0')

from gi.repository import Gst, GstRtspServer, GObject

# Initialize GStreamer
Gst.init(None)

# Create an RTSP server
class RTSPServer:
    def __init__(self):
        # Create a new RTSP server instance
        self.server = GstRtspServer.RTSPServer()

        # Set the server address and port
        self.server.set_address('0.0.0.0')  # Listen on all interfaces
        self.server.set_service('8554')  # Default RTSP port is 554, but we use 8554 for testing

        # Create a media factory and set the pipeline for streaming
        self.factory = GstRtspServer.RTSPMediaFactory()
        self.factory.set_launch("(videotestsrc is-live=true ! video/x-raw,format=I420,width=1280,height=720 ! x264enc ! rtph264pay name=pay0 pt=96) "
                                "(audiotestsrc is-live=true ! audio/x-raw,rate=44100,channels=2 ! audioconvert ! lamemp3enc ! rtpmpapay name=pay1 pt=97)")

        # Add the media factory to the server
        self.server.get_mount_points().add_factory('/test', self.factory)

    def start(self):
        # Start the RTSP server
        self.server.attach(None)
        print("RTSP server is running...")
        loop = GObject.MainLoop()
        loop.run()

# Create and start the server
rtsp_server = RTSPServer()
rtsp_server.start()
