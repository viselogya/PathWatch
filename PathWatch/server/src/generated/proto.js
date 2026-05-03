/*eslint-disable block-scoped-var, id-length, no-control-regex, no-magic-numbers, no-prototype-builtins, no-redeclare, no-shadow, no-var, sort-vars*/
import * as $protobuf from "protobufjs/minimal";

// Common aliases
const $Reader = $protobuf.Reader, $Writer = $protobuf.Writer, $util = $protobuf.util;

// Exported root namespace
const $root = $protobuf.roots["default"] || ($protobuf.roots["default"] = {});

export const agent = $root.agent = (() => {

    /**
     * Namespace agent.
     * @exports agent
     * @namespace
     */
    const agent = {};

    agent.transport = (function() {

        /**
         * Namespace transport.
         * @memberof agent
         * @namespace
         */
        const transport = {};

        transport.RemoteIngestEnvelope = (function() {

            /**
             * Properties of a RemoteIngestEnvelope.
             * @memberof agent.transport
             * @interface IRemoteIngestEnvelope
             * @property {string|null} [agentInstanceId] RemoteIngestEnvelope agentInstanceId
             * @property {FileSystemHook.IFileSystemHookProtocol|null} [fileSystemEvent] RemoteIngestEnvelope fileSystemEvent
             * @property {string|null} [processExecutableName] RemoteIngestEnvelope processExecutableName
             */

            /**
             * Constructs a new RemoteIngestEnvelope.
             * @memberof agent.transport
             * @classdesc Represents a RemoteIngestEnvelope.
             * @implements IRemoteIngestEnvelope
             * @constructor
             * @param {agent.transport.IRemoteIngestEnvelope=} [properties] Properties to set
             */
            function RemoteIngestEnvelope(properties) {
                if (properties)
                    for (let keys = Object.keys(properties), i = 0; i < keys.length; ++i)
                        if (properties[keys[i]] != null)
                            this[keys[i]] = properties[keys[i]];
            }

            /**
             * RemoteIngestEnvelope agentInstanceId.
             * @member {string} agentInstanceId
             * @memberof agent.transport.RemoteIngestEnvelope
             * @instance
             */
            RemoteIngestEnvelope.prototype.agentInstanceId = "";

            /**
             * RemoteIngestEnvelope fileSystemEvent.
             * @member {FileSystemHook.IFileSystemHookProtocol|null|undefined} fileSystemEvent
             * @memberof agent.transport.RemoteIngestEnvelope
             * @instance
             */
            RemoteIngestEnvelope.prototype.fileSystemEvent = null;

            /**
             * RemoteIngestEnvelope processExecutableName.
             * @member {string} processExecutableName
             * @memberof agent.transport.RemoteIngestEnvelope
             * @instance
             */
            RemoteIngestEnvelope.prototype.processExecutableName = "";

            /**
             * Creates a new RemoteIngestEnvelope instance using the specified properties.
             * @function create
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {agent.transport.IRemoteIngestEnvelope=} [properties] Properties to set
             * @returns {agent.transport.RemoteIngestEnvelope} RemoteIngestEnvelope instance
             */
            RemoteIngestEnvelope.create = function create(properties) {
                return new RemoteIngestEnvelope(properties);
            };

            /**
             * Encodes the specified RemoteIngestEnvelope message. Does not implicitly {@link agent.transport.RemoteIngestEnvelope.verify|verify} messages.
             * @function encode
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {agent.transport.IRemoteIngestEnvelope} message RemoteIngestEnvelope message or plain object to encode
             * @param {$protobuf.Writer} [writer] Writer to encode to
             * @returns {$protobuf.Writer} Writer
             */
            RemoteIngestEnvelope.encode = function encode(message, writer) {
                if (!writer)
                    writer = $Writer.create();
                if (message.agentInstanceId != null && Object.hasOwnProperty.call(message, "agentInstanceId"))
                    writer.uint32(/* id 1, wireType 2 =*/10).string(message.agentInstanceId);
                if (message.fileSystemEvent != null && Object.hasOwnProperty.call(message, "fileSystemEvent"))
                    $root.FileSystemHook.FileSystemHookProtocol.encode(message.fileSystemEvent, writer.uint32(/* id 2, wireType 2 =*/18).fork()).ldelim();
                if (message.processExecutableName != null && Object.hasOwnProperty.call(message, "processExecutableName"))
                    writer.uint32(/* id 3, wireType 2 =*/26).string(message.processExecutableName);
                return writer;
            };

            /**
             * Encodes the specified RemoteIngestEnvelope message, length delimited. Does not implicitly {@link agent.transport.RemoteIngestEnvelope.verify|verify} messages.
             * @function encodeDelimited
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {agent.transport.IRemoteIngestEnvelope} message RemoteIngestEnvelope message or plain object to encode
             * @param {$protobuf.Writer} [writer] Writer to encode to
             * @returns {$protobuf.Writer} Writer
             */
            RemoteIngestEnvelope.encodeDelimited = function encodeDelimited(message, writer) {
                return this.encode(message, writer).ldelim();
            };

            /**
             * Decodes a RemoteIngestEnvelope message from the specified reader or buffer.
             * @function decode
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {$protobuf.Reader|Uint8Array} reader Reader or buffer to decode from
             * @param {number} [length] Message length if known beforehand
             * @returns {agent.transport.RemoteIngestEnvelope} RemoteIngestEnvelope
             * @throws {Error} If the payload is not a reader or valid buffer
             * @throws {$protobuf.util.ProtocolError} If required fields are missing
             */
            RemoteIngestEnvelope.decode = function decode(reader, length, error) {
                if (!(reader instanceof $Reader))
                    reader = $Reader.create(reader);
                let end = length === undefined ? reader.len : reader.pos + length, message = new $root.agent.transport.RemoteIngestEnvelope();
                while (reader.pos < end) {
                    let tag = reader.uint32();
                    if (tag === error)
                        break;
                    switch (tag >>> 3) {
                    case 1: {
                            message.agentInstanceId = reader.string();
                            break;
                        }
                    case 2: {
                            message.fileSystemEvent = $root.FileSystemHook.FileSystemHookProtocol.decode(reader, reader.uint32());
                            break;
                        }
                    case 3: {
                            message.processExecutableName = reader.string();
                            break;
                        }
                    default:
                        reader.skipType(tag & 7);
                        break;
                    }
                }
                return message;
            };

            /**
             * Decodes a RemoteIngestEnvelope message from the specified reader or buffer, length delimited.
             * @function decodeDelimited
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {$protobuf.Reader|Uint8Array} reader Reader or buffer to decode from
             * @returns {agent.transport.RemoteIngestEnvelope} RemoteIngestEnvelope
             * @throws {Error} If the payload is not a reader or valid buffer
             * @throws {$protobuf.util.ProtocolError} If required fields are missing
             */
            RemoteIngestEnvelope.decodeDelimited = function decodeDelimited(reader) {
                if (!(reader instanceof $Reader))
                    reader = new $Reader(reader);
                return this.decode(reader, reader.uint32());
            };

            /**
             * Verifies a RemoteIngestEnvelope message.
             * @function verify
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {Object.<string,*>} message Plain object to verify
             * @returns {string|null} `null` if valid, otherwise the reason why it is not
             */
            RemoteIngestEnvelope.verify = function verify(message) {
                if (typeof message !== "object" || message === null)
                    return "object expected";
                if (message.agentInstanceId != null && message.hasOwnProperty("agentInstanceId"))
                    if (!$util.isString(message.agentInstanceId))
                        return "agentInstanceId: string expected";
                if (message.fileSystemEvent != null && message.hasOwnProperty("fileSystemEvent")) {
                    let error = $root.FileSystemHook.FileSystemHookProtocol.verify(message.fileSystemEvent);
                    if (error)
                        return "fileSystemEvent." + error;
                }
                if (message.processExecutableName != null && message.hasOwnProperty("processExecutableName"))
                    if (!$util.isString(message.processExecutableName))
                        return "processExecutableName: string expected";
                return null;
            };

            /**
             * Creates a RemoteIngestEnvelope message from a plain object. Also converts values to their respective internal types.
             * @function fromObject
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {Object.<string,*>} object Plain object
             * @returns {agent.transport.RemoteIngestEnvelope} RemoteIngestEnvelope
             */
            RemoteIngestEnvelope.fromObject = function fromObject(object) {
                if (object instanceof $root.agent.transport.RemoteIngestEnvelope)
                    return object;
                let message = new $root.agent.transport.RemoteIngestEnvelope();
                if (object.agentInstanceId != null)
                    message.agentInstanceId = String(object.agentInstanceId);
                if (object.fileSystemEvent != null) {
                    if (typeof object.fileSystemEvent !== "object")
                        throw TypeError(".agent.transport.RemoteIngestEnvelope.fileSystemEvent: object expected");
                    message.fileSystemEvent = $root.FileSystemHook.FileSystemHookProtocol.fromObject(object.fileSystemEvent);
                }
                if (object.processExecutableName != null)
                    message.processExecutableName = String(object.processExecutableName);
                return message;
            };

            /**
             * Creates a plain object from a RemoteIngestEnvelope message. Also converts values to other types if specified.
             * @function toObject
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {agent.transport.RemoteIngestEnvelope} message RemoteIngestEnvelope
             * @param {$protobuf.IConversionOptions} [options] Conversion options
             * @returns {Object.<string,*>} Plain object
             */
            RemoteIngestEnvelope.toObject = function toObject(message, options) {
                if (!options)
                    options = {};
                let object = {};
                if (options.defaults) {
                    object.agentInstanceId = "";
                    object.fileSystemEvent = null;
                    object.processExecutableName = "";
                }
                if (message.agentInstanceId != null && message.hasOwnProperty("agentInstanceId"))
                    object.agentInstanceId = message.agentInstanceId;
                if (message.fileSystemEvent != null && message.hasOwnProperty("fileSystemEvent"))
                    object.fileSystemEvent = $root.FileSystemHook.FileSystemHookProtocol.toObject(message.fileSystemEvent, options);
                if (message.processExecutableName != null && message.hasOwnProperty("processExecutableName"))
                    object.processExecutableName = message.processExecutableName;
                return object;
            };

            /**
             * Converts this RemoteIngestEnvelope to JSON.
             * @function toJSON
             * @memberof agent.transport.RemoteIngestEnvelope
             * @instance
             * @returns {Object.<string,*>} JSON object
             */
            RemoteIngestEnvelope.prototype.toJSON = function toJSON() {
                return this.constructor.toObject(this, $protobuf.util.toJSONOptions);
            };

            /**
             * Gets the default type url for RemoteIngestEnvelope
             * @function getTypeUrl
             * @memberof agent.transport.RemoteIngestEnvelope
             * @static
             * @param {string} [typeUrlPrefix] your custom typeUrlPrefix(default "type.googleapis.com")
             * @returns {string} The default type url
             */
            RemoteIngestEnvelope.getTypeUrl = function getTypeUrl(typeUrlPrefix) {
                if (typeUrlPrefix === undefined) {
                    typeUrlPrefix = "type.googleapis.com";
                }
                return typeUrlPrefix + "/agent.transport.RemoteIngestEnvelope";
            };

            return RemoteIngestEnvelope;
        })();

        return transport;
    })();

    return agent;
})();

export const FileSystemHook = $root.FileSystemHook = (() => {

    /**
     * Namespace FileSystemHook.
     * @exports FileSystemHook
     * @namespace
     */
    const FileSystemHook = {};

    FileSystemHook.ProcessInfo = (function() {

        /**
         * Properties of a ProcessInfo.
         * @memberof FileSystemHook
         * @interface IProcessInfo
         * @property {number|null} [pid] ProcessInfo pid
         * @property {string|null} [path] ProcessInfo path
         * @property {number|null} [architecture] ProcessInfo architecture
         */

        /**
         * Constructs a new ProcessInfo.
         * @memberof FileSystemHook
         * @classdesc Represents a ProcessInfo.
         * @implements IProcessInfo
         * @constructor
         * @param {FileSystemHook.IProcessInfo=} [properties] Properties to set
         */
        function ProcessInfo(properties) {
            if (properties)
                for (let keys = Object.keys(properties), i = 0; i < keys.length; ++i)
                    if (properties[keys[i]] != null)
                        this[keys[i]] = properties[keys[i]];
        }

        /**
         * ProcessInfo pid.
         * @member {number} pid
         * @memberof FileSystemHook.ProcessInfo
         * @instance
         */
        ProcessInfo.prototype.pid = 0;

        /**
         * ProcessInfo path.
         * @member {string} path
         * @memberof FileSystemHook.ProcessInfo
         * @instance
         */
        ProcessInfo.prototype.path = "";

        /**
         * ProcessInfo architecture.
         * @member {number} architecture
         * @memberof FileSystemHook.ProcessInfo
         * @instance
         */
        ProcessInfo.prototype.architecture = 0;

        /**
         * Creates a new ProcessInfo instance using the specified properties.
         * @function create
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {FileSystemHook.IProcessInfo=} [properties] Properties to set
         * @returns {FileSystemHook.ProcessInfo} ProcessInfo instance
         */
        ProcessInfo.create = function create(properties) {
            return new ProcessInfo(properties);
        };

        /**
         * Encodes the specified ProcessInfo message. Does not implicitly {@link FileSystemHook.ProcessInfo.verify|verify} messages.
         * @function encode
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {FileSystemHook.IProcessInfo} message ProcessInfo message or plain object to encode
         * @param {$protobuf.Writer} [writer] Writer to encode to
         * @returns {$protobuf.Writer} Writer
         */
        ProcessInfo.encode = function encode(message, writer) {
            if (!writer)
                writer = $Writer.create();
            if (message.pid != null && Object.hasOwnProperty.call(message, "pid"))
                writer.uint32(/* id 1, wireType 0 =*/8).int32(message.pid);
            if (message.path != null && Object.hasOwnProperty.call(message, "path"))
                writer.uint32(/* id 2, wireType 2 =*/18).string(message.path);
            if (message.architecture != null && Object.hasOwnProperty.call(message, "architecture"))
                writer.uint32(/* id 3, wireType 0 =*/24).int32(message.architecture);
            return writer;
        };

        /**
         * Encodes the specified ProcessInfo message, length delimited. Does not implicitly {@link FileSystemHook.ProcessInfo.verify|verify} messages.
         * @function encodeDelimited
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {FileSystemHook.IProcessInfo} message ProcessInfo message or plain object to encode
         * @param {$protobuf.Writer} [writer] Writer to encode to
         * @returns {$protobuf.Writer} Writer
         */
        ProcessInfo.encodeDelimited = function encodeDelimited(message, writer) {
            return this.encode(message, writer).ldelim();
        };

        /**
         * Decodes a ProcessInfo message from the specified reader or buffer.
         * @function decode
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {$protobuf.Reader|Uint8Array} reader Reader or buffer to decode from
         * @param {number} [length] Message length if known beforehand
         * @returns {FileSystemHook.ProcessInfo} ProcessInfo
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        ProcessInfo.decode = function decode(reader, length, error) {
            if (!(reader instanceof $Reader))
                reader = $Reader.create(reader);
            let end = length === undefined ? reader.len : reader.pos + length, message = new $root.FileSystemHook.ProcessInfo();
            while (reader.pos < end) {
                let tag = reader.uint32();
                if (tag === error)
                    break;
                switch (tag >>> 3) {
                case 1: {
                        message.pid = reader.int32();
                        break;
                    }
                case 2: {
                        message.path = reader.string();
                        break;
                    }
                case 3: {
                        message.architecture = reader.int32();
                        break;
                    }
                default:
                    reader.skipType(tag & 7);
                    break;
                }
            }
            return message;
        };

        /**
         * Decodes a ProcessInfo message from the specified reader or buffer, length delimited.
         * @function decodeDelimited
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {$protobuf.Reader|Uint8Array} reader Reader or buffer to decode from
         * @returns {FileSystemHook.ProcessInfo} ProcessInfo
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        ProcessInfo.decodeDelimited = function decodeDelimited(reader) {
            if (!(reader instanceof $Reader))
                reader = new $Reader(reader);
            return this.decode(reader, reader.uint32());
        };

        /**
         * Verifies a ProcessInfo message.
         * @function verify
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {Object.<string,*>} message Plain object to verify
         * @returns {string|null} `null` if valid, otherwise the reason why it is not
         */
        ProcessInfo.verify = function verify(message) {
            if (typeof message !== "object" || message === null)
                return "object expected";
            if (message.pid != null && message.hasOwnProperty("pid"))
                if (!$util.isInteger(message.pid))
                    return "pid: integer expected";
            if (message.path != null && message.hasOwnProperty("path"))
                if (!$util.isString(message.path))
                    return "path: string expected";
            if (message.architecture != null && message.hasOwnProperty("architecture"))
                if (!$util.isInteger(message.architecture))
                    return "architecture: integer expected";
            return null;
        };

        /**
         * Creates a ProcessInfo message from a plain object. Also converts values to their respective internal types.
         * @function fromObject
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {Object.<string,*>} object Plain object
         * @returns {FileSystemHook.ProcessInfo} ProcessInfo
         */
        ProcessInfo.fromObject = function fromObject(object) {
            if (object instanceof $root.FileSystemHook.ProcessInfo)
                return object;
            let message = new $root.FileSystemHook.ProcessInfo();
            if (object.pid != null)
                message.pid = object.pid | 0;
            if (object.path != null)
                message.path = String(object.path);
            if (object.architecture != null)
                message.architecture = object.architecture | 0;
            return message;
        };

        /**
         * Creates a plain object from a ProcessInfo message. Also converts values to other types if specified.
         * @function toObject
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {FileSystemHook.ProcessInfo} message ProcessInfo
         * @param {$protobuf.IConversionOptions} [options] Conversion options
         * @returns {Object.<string,*>} Plain object
         */
        ProcessInfo.toObject = function toObject(message, options) {
            if (!options)
                options = {};
            let object = {};
            if (options.defaults) {
                object.pid = 0;
                object.path = "";
                object.architecture = 0;
            }
            if (message.pid != null && message.hasOwnProperty("pid"))
                object.pid = message.pid;
            if (message.path != null && message.hasOwnProperty("path"))
                object.path = message.path;
            if (message.architecture != null && message.hasOwnProperty("architecture"))
                object.architecture = message.architecture;
            return object;
        };

        /**
         * Converts this ProcessInfo to JSON.
         * @function toJSON
         * @memberof FileSystemHook.ProcessInfo
         * @instance
         * @returns {Object.<string,*>} JSON object
         */
        ProcessInfo.prototype.toJSON = function toJSON() {
            return this.constructor.toObject(this, $protobuf.util.toJSONOptions);
        };

        /**
         * Gets the default type url for ProcessInfo
         * @function getTypeUrl
         * @memberof FileSystemHook.ProcessInfo
         * @static
         * @param {string} [typeUrlPrefix] your custom typeUrlPrefix(default "type.googleapis.com")
         * @returns {string} The default type url
         */
        ProcessInfo.getTypeUrl = function getTypeUrl(typeUrlPrefix) {
            if (typeUrlPrefix === undefined) {
                typeUrlPrefix = "type.googleapis.com";
            }
            return typeUrlPrefix + "/FileSystemHook.ProcessInfo";
        };

        return ProcessInfo;
    })();

    FileSystemHook.FileSystemHookProtocol = (function() {

        /**
         * Properties of a FileSystemHookProtocol.
         * @memberof FileSystemHook
         * @interface IFileSystemHookProtocol
         * @property {FileSystemHook.IProcessInfo|null} [processInfo] FileSystemHookProtocol processInfo
         * @property {string|null} [filePath] FileSystemHookProtocol filePath
         * @property {number|null} [operationType] FileSystemHookProtocol operationType
         * @property {number|null} [desiredAccess] FileSystemHookProtocol desiredAccess
         * @property {number|null} [shareMode] FileSystemHookProtocol shareMode
         * @property {number|null} [creationDisposition] FileSystemHookProtocol creationDisposition
         * @property {number|null} [flagsAndAttributes] FileSystemHookProtocol flagsAndAttributes
         * @property {number|null} [bytesToWrite] FileSystemHookProtocol bytesToWrite
         * @property {number|Long|null} [fileOffset] FileSystemHookProtocol fileOffset
         */

        /**
         * Constructs a new FileSystemHookProtocol.
         * @memberof FileSystemHook
         * @classdesc Represents a FileSystemHookProtocol.
         * @implements IFileSystemHookProtocol
         * @constructor
         * @param {FileSystemHook.IFileSystemHookProtocol=} [properties] Properties to set
         */
        function FileSystemHookProtocol(properties) {
            if (properties)
                for (let keys = Object.keys(properties), i = 0; i < keys.length; ++i)
                    if (properties[keys[i]] != null)
                        this[keys[i]] = properties[keys[i]];
        }

        /**
         * FileSystemHookProtocol processInfo.
         * @member {FileSystemHook.IProcessInfo|null|undefined} processInfo
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.processInfo = null;

        /**
         * FileSystemHookProtocol filePath.
         * @member {string} filePath
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.filePath = "";

        /**
         * FileSystemHookProtocol operationType.
         * @member {number} operationType
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.operationType = 0;

        /**
         * FileSystemHookProtocol desiredAccess.
         * @member {number} desiredAccess
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.desiredAccess = 0;

        /**
         * FileSystemHookProtocol shareMode.
         * @member {number} shareMode
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.shareMode = 0;

        /**
         * FileSystemHookProtocol creationDisposition.
         * @member {number} creationDisposition
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.creationDisposition = 0;

        /**
         * FileSystemHookProtocol flagsAndAttributes.
         * @member {number} flagsAndAttributes
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.flagsAndAttributes = 0;

        /**
         * FileSystemHookProtocol bytesToWrite.
         * @member {number} bytesToWrite
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.bytesToWrite = 0;

        /**
         * FileSystemHookProtocol fileOffset.
         * @member {number|Long} fileOffset
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         */
        FileSystemHookProtocol.prototype.fileOffset = $util.Long ? $util.Long.fromBits(0,0,true) : 0;

        /**
         * Creates a new FileSystemHookProtocol instance using the specified properties.
         * @function create
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {FileSystemHook.IFileSystemHookProtocol=} [properties] Properties to set
         * @returns {FileSystemHook.FileSystemHookProtocol} FileSystemHookProtocol instance
         */
        FileSystemHookProtocol.create = function create(properties) {
            return new FileSystemHookProtocol(properties);
        };

        /**
         * Encodes the specified FileSystemHookProtocol message. Does not implicitly {@link FileSystemHook.FileSystemHookProtocol.verify|verify} messages.
         * @function encode
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {FileSystemHook.IFileSystemHookProtocol} message FileSystemHookProtocol message or plain object to encode
         * @param {$protobuf.Writer} [writer] Writer to encode to
         * @returns {$protobuf.Writer} Writer
         */
        FileSystemHookProtocol.encode = function encode(message, writer) {
            if (!writer)
                writer = $Writer.create();
            if (message.processInfo != null && Object.hasOwnProperty.call(message, "processInfo"))
                $root.FileSystemHook.ProcessInfo.encode(message.processInfo, writer.uint32(/* id 1, wireType 2 =*/10).fork()).ldelim();
            if (message.filePath != null && Object.hasOwnProperty.call(message, "filePath"))
                writer.uint32(/* id 2, wireType 2 =*/18).string(message.filePath);
            if (message.operationType != null && Object.hasOwnProperty.call(message, "operationType"))
                writer.uint32(/* id 3, wireType 0 =*/24).int32(message.operationType);
            if (message.desiredAccess != null && Object.hasOwnProperty.call(message, "desiredAccess"))
                writer.uint32(/* id 4, wireType 0 =*/32).uint32(message.desiredAccess);
            if (message.shareMode != null && Object.hasOwnProperty.call(message, "shareMode"))
                writer.uint32(/* id 5, wireType 0 =*/40).uint32(message.shareMode);
            if (message.creationDisposition != null && Object.hasOwnProperty.call(message, "creationDisposition"))
                writer.uint32(/* id 6, wireType 0 =*/48).uint32(message.creationDisposition);
            if (message.flagsAndAttributes != null && Object.hasOwnProperty.call(message, "flagsAndAttributes"))
                writer.uint32(/* id 7, wireType 0 =*/56).uint32(message.flagsAndAttributes);
            if (message.bytesToWrite != null && Object.hasOwnProperty.call(message, "bytesToWrite"))
                writer.uint32(/* id 8, wireType 0 =*/64).uint32(message.bytesToWrite);
            if (message.fileOffset != null && Object.hasOwnProperty.call(message, "fileOffset"))
                writer.uint32(/* id 9, wireType 0 =*/72).uint64(message.fileOffset);
            return writer;
        };

        /**
         * Encodes the specified FileSystemHookProtocol message, length delimited. Does not implicitly {@link FileSystemHook.FileSystemHookProtocol.verify|verify} messages.
         * @function encodeDelimited
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {FileSystemHook.IFileSystemHookProtocol} message FileSystemHookProtocol message or plain object to encode
         * @param {$protobuf.Writer} [writer] Writer to encode to
         * @returns {$protobuf.Writer} Writer
         */
        FileSystemHookProtocol.encodeDelimited = function encodeDelimited(message, writer) {
            return this.encode(message, writer).ldelim();
        };

        /**
         * Decodes a FileSystemHookProtocol message from the specified reader or buffer.
         * @function decode
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {$protobuf.Reader|Uint8Array} reader Reader or buffer to decode from
         * @param {number} [length] Message length if known beforehand
         * @returns {FileSystemHook.FileSystemHookProtocol} FileSystemHookProtocol
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        FileSystemHookProtocol.decode = function decode(reader, length, error) {
            if (!(reader instanceof $Reader))
                reader = $Reader.create(reader);
            let end = length === undefined ? reader.len : reader.pos + length, message = new $root.FileSystemHook.FileSystemHookProtocol();
            while (reader.pos < end) {
                let tag = reader.uint32();
                if (tag === error)
                    break;
                switch (tag >>> 3) {
                case 1: {
                        message.processInfo = $root.FileSystemHook.ProcessInfo.decode(reader, reader.uint32());
                        break;
                    }
                case 2: {
                        message.filePath = reader.string();
                        break;
                    }
                case 3: {
                        message.operationType = reader.int32();
                        break;
                    }
                case 4: {
                        message.desiredAccess = reader.uint32();
                        break;
                    }
                case 5: {
                        message.shareMode = reader.uint32();
                        break;
                    }
                case 6: {
                        message.creationDisposition = reader.uint32();
                        break;
                    }
                case 7: {
                        message.flagsAndAttributes = reader.uint32();
                        break;
                    }
                case 8: {
                        message.bytesToWrite = reader.uint32();
                        break;
                    }
                case 9: {
                        message.fileOffset = reader.uint64();
                        break;
                    }
                default:
                    reader.skipType(tag & 7);
                    break;
                }
            }
            return message;
        };

        /**
         * Decodes a FileSystemHookProtocol message from the specified reader or buffer, length delimited.
         * @function decodeDelimited
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {$protobuf.Reader|Uint8Array} reader Reader or buffer to decode from
         * @returns {FileSystemHook.FileSystemHookProtocol} FileSystemHookProtocol
         * @throws {Error} If the payload is not a reader or valid buffer
         * @throws {$protobuf.util.ProtocolError} If required fields are missing
         */
        FileSystemHookProtocol.decodeDelimited = function decodeDelimited(reader) {
            if (!(reader instanceof $Reader))
                reader = new $Reader(reader);
            return this.decode(reader, reader.uint32());
        };

        /**
         * Verifies a FileSystemHookProtocol message.
         * @function verify
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {Object.<string,*>} message Plain object to verify
         * @returns {string|null} `null` if valid, otherwise the reason why it is not
         */
        FileSystemHookProtocol.verify = function verify(message) {
            if (typeof message !== "object" || message === null)
                return "object expected";
            if (message.processInfo != null && message.hasOwnProperty("processInfo")) {
                let error = $root.FileSystemHook.ProcessInfo.verify(message.processInfo);
                if (error)
                    return "processInfo." + error;
            }
            if (message.filePath != null && message.hasOwnProperty("filePath"))
                if (!$util.isString(message.filePath))
                    return "filePath: string expected";
            if (message.operationType != null && message.hasOwnProperty("operationType"))
                if (!$util.isInteger(message.operationType))
                    return "operationType: integer expected";
            if (message.desiredAccess != null && message.hasOwnProperty("desiredAccess"))
                if (!$util.isInteger(message.desiredAccess))
                    return "desiredAccess: integer expected";
            if (message.shareMode != null && message.hasOwnProperty("shareMode"))
                if (!$util.isInteger(message.shareMode))
                    return "shareMode: integer expected";
            if (message.creationDisposition != null && message.hasOwnProperty("creationDisposition"))
                if (!$util.isInteger(message.creationDisposition))
                    return "creationDisposition: integer expected";
            if (message.flagsAndAttributes != null && message.hasOwnProperty("flagsAndAttributes"))
                if (!$util.isInteger(message.flagsAndAttributes))
                    return "flagsAndAttributes: integer expected";
            if (message.bytesToWrite != null && message.hasOwnProperty("bytesToWrite"))
                if (!$util.isInteger(message.bytesToWrite))
                    return "bytesToWrite: integer expected";
            if (message.fileOffset != null && message.hasOwnProperty("fileOffset"))
                if (!$util.isInteger(message.fileOffset) && !(message.fileOffset && $util.isInteger(message.fileOffset.low) && $util.isInteger(message.fileOffset.high)))
                    return "fileOffset: integer|Long expected";
            return null;
        };

        /**
         * Creates a FileSystemHookProtocol message from a plain object. Also converts values to their respective internal types.
         * @function fromObject
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {Object.<string,*>} object Plain object
         * @returns {FileSystemHook.FileSystemHookProtocol} FileSystemHookProtocol
         */
        FileSystemHookProtocol.fromObject = function fromObject(object) {
            if (object instanceof $root.FileSystemHook.FileSystemHookProtocol)
                return object;
            let message = new $root.FileSystemHook.FileSystemHookProtocol();
            if (object.processInfo != null) {
                if (typeof object.processInfo !== "object")
                    throw TypeError(".FileSystemHook.FileSystemHookProtocol.processInfo: object expected");
                message.processInfo = $root.FileSystemHook.ProcessInfo.fromObject(object.processInfo);
            }
            if (object.filePath != null)
                message.filePath = String(object.filePath);
            if (object.operationType != null)
                message.operationType = object.operationType | 0;
            if (object.desiredAccess != null)
                message.desiredAccess = object.desiredAccess >>> 0;
            if (object.shareMode != null)
                message.shareMode = object.shareMode >>> 0;
            if (object.creationDisposition != null)
                message.creationDisposition = object.creationDisposition >>> 0;
            if (object.flagsAndAttributes != null)
                message.flagsAndAttributes = object.flagsAndAttributes >>> 0;
            if (object.bytesToWrite != null)
                message.bytesToWrite = object.bytesToWrite >>> 0;
            if (object.fileOffset != null)
                if ($util.Long)
                    (message.fileOffset = $util.Long.fromValue(object.fileOffset)).unsigned = true;
                else if (typeof object.fileOffset === "string")
                    message.fileOffset = parseInt(object.fileOffset, 10);
                else if (typeof object.fileOffset === "number")
                    message.fileOffset = object.fileOffset;
                else if (typeof object.fileOffset === "object")
                    message.fileOffset = new $util.LongBits(object.fileOffset.low >>> 0, object.fileOffset.high >>> 0).toNumber(true);
            return message;
        };

        /**
         * Creates a plain object from a FileSystemHookProtocol message. Also converts values to other types if specified.
         * @function toObject
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {FileSystemHook.FileSystemHookProtocol} message FileSystemHookProtocol
         * @param {$protobuf.IConversionOptions} [options] Conversion options
         * @returns {Object.<string,*>} Plain object
         */
        FileSystemHookProtocol.toObject = function toObject(message, options) {
            if (!options)
                options = {};
            let object = {};
            if (options.defaults) {
                object.processInfo = null;
                object.filePath = "";
                object.operationType = 0;
                object.desiredAccess = 0;
                object.shareMode = 0;
                object.creationDisposition = 0;
                object.flagsAndAttributes = 0;
                object.bytesToWrite = 0;
                if ($util.Long) {
                    let long = new $util.Long(0, 0, true);
                    object.fileOffset = options.longs === String ? long.toString() : options.longs === Number ? long.toNumber() : long;
                } else
                    object.fileOffset = options.longs === String ? "0" : 0;
            }
            if (message.processInfo != null && message.hasOwnProperty("processInfo"))
                object.processInfo = $root.FileSystemHook.ProcessInfo.toObject(message.processInfo, options);
            if (message.filePath != null && message.hasOwnProperty("filePath"))
                object.filePath = message.filePath;
            if (message.operationType != null && message.hasOwnProperty("operationType"))
                object.operationType = message.operationType;
            if (message.desiredAccess != null && message.hasOwnProperty("desiredAccess"))
                object.desiredAccess = message.desiredAccess;
            if (message.shareMode != null && message.hasOwnProperty("shareMode"))
                object.shareMode = message.shareMode;
            if (message.creationDisposition != null && message.hasOwnProperty("creationDisposition"))
                object.creationDisposition = message.creationDisposition;
            if (message.flagsAndAttributes != null && message.hasOwnProperty("flagsAndAttributes"))
                object.flagsAndAttributes = message.flagsAndAttributes;
            if (message.bytesToWrite != null && message.hasOwnProperty("bytesToWrite"))
                object.bytesToWrite = message.bytesToWrite;
            if (message.fileOffset != null && message.hasOwnProperty("fileOffset"))
                if (typeof message.fileOffset === "number")
                    object.fileOffset = options.longs === String ? String(message.fileOffset) : message.fileOffset;
                else
                    object.fileOffset = options.longs === String ? $util.Long.prototype.toString.call(message.fileOffset) : options.longs === Number ? new $util.LongBits(message.fileOffset.low >>> 0, message.fileOffset.high >>> 0).toNumber(true) : message.fileOffset;
            return object;
        };

        /**
         * Converts this FileSystemHookProtocol to JSON.
         * @function toJSON
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @instance
         * @returns {Object.<string,*>} JSON object
         */
        FileSystemHookProtocol.prototype.toJSON = function toJSON() {
            return this.constructor.toObject(this, $protobuf.util.toJSONOptions);
        };

        /**
         * Gets the default type url for FileSystemHookProtocol
         * @function getTypeUrl
         * @memberof FileSystemHook.FileSystemHookProtocol
         * @static
         * @param {string} [typeUrlPrefix] your custom typeUrlPrefix(default "type.googleapis.com")
         * @returns {string} The default type url
         */
        FileSystemHookProtocol.getTypeUrl = function getTypeUrl(typeUrlPrefix) {
            if (typeUrlPrefix === undefined) {
                typeUrlPrefix = "type.googleapis.com";
            }
            return typeUrlPrefix + "/FileSystemHook.FileSystemHookProtocol";
        };

        return FileSystemHookProtocol;
    })();

    return FileSystemHook;
})();

export { $root as default };
